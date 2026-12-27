#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include <string.h>

#include <link.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/ptrace.h>
#include <sys/wait.h>

#include <elf.h>
#include <unistd.h>

#define LOG_TAG "zygisk-injector" LP_SELECT("32", "64")

#include "entry_status.h"
#include "misc.h"
#include "utils.h"

/* Bionic's <sys/ptrace.h> does not always expose these (Linux 5.3+). */
#ifndef PTRACE_EVENTMSG_SYSCALL_ENTRY
#define PTRACE_EVENTMSG_SYSCALL_ENTRY 1
#endif
#ifndef PTRACE_EVENTMSG_SYSCALL_EXIT
#define PTRACE_EVENTMSG_SYSCALL_EXIT 2
#endif

#include "remote_csoloader.h"

bool inject_on_main(int pid, const char *lib_path, uintptr_t libc_init_target, uintptr_t libc_init_got_slot, bool is_tango) {
  LOGI("injecting %s to zygote %d via GOT hook", lib_path, pid);

  uintptr_t break_addr = (uintptr_t)((intptr_t)(-0x0F & ~1) | (intptr_t)(libc_init_target & 1));
  if (!ptrace_poke_uintptr(pid, libc_init_got_slot, break_addr)) {
    LOGE("Failed to patch GOT slot with break_addr");

    return false;
  }

  if (ptrace(PTRACE_CONT, pid, 0, 0) == -1) {
    PLOGE("Failed to continue to GOT break");

    /* FIX(ptracer-audit F1): never leave the GOT slot poisoned on a failure path. */
    ptrace_poke_uintptr(pid, libc_init_got_slot, libc_init_target);

    return false;
  }

  int status = 0;
  wait_for_trace(pid, &status, __WALL);

  if (!WIFSTOPPED(status) || WSTOPSIG(status) != SIGSEGV) {
    char status_str[64];
    parse_status(status, status_str, sizeof(status_str));

    LOGE("expected SIGSEGV on __libc_init GOT call, got: %s", status_str);

    if (WIFSTOPPED(status)) ptrace_poke_uintptr(pid, libc_init_got_slot, libc_init_target);

    return false;
  }

  /* INFO: Linux had a bug where in some paths ptrace_message would not be cleared (#191, #171).
             For Linux 5.3+, it can be fixed with a stop + resume. However, older kernels require
             a seccomp filter to be fixed.
            
            However, a seccomp filter can be detected because there's a hardcoded limit for how
              many can be set. So, despite being only made when it cannot be analyzed in /proc/self/status,
              an app can count how many it needs to create to reach the limit to know how many were installed.
              
            So, to not set the filter needlessly, we can just check if the stale message is there, so it does not
              depend on checking versions, since old kernels may have the backported fix. */
  unsigned long ptrace_msg = 0;
  if (ptrace(PTRACE_GETEVENTMSG, pid, 0, &ptrace_msg) == -1) {
    /* INFO: The message only decides whether the stale-message clear runs; never abort injection for it. */
    PLOGE("Failed to get ptrace message, assuming none");

    ptrace_msg = 0;
  }

  /* FIX(F6): on Linux 5.3+ a syscall-entry/exit stop sets ptrace_message to
       PTRACE_EVENTMSG_SYSCALL_ENTRY(1) / _EXIT(2), and wait_linker_ready() drove
       the tracee through many such stops right before this signal-delivery stop.
       So a value of 1 or 2 here is the tracer's OWN recent syscall stop, not a
       pre-existing stale message an app would observe; installing the detectable
       seccomp filter for it is the exact needless case the probe tries to avoid.
       A genuine stale message from the #191/#171 leak carries a fork/exit value,
       never the 1/2 syscall markers (which only exist on 5.3+, where a stop
       already resets the field). So treat only a non-syscall-marker value as a
       real leak. A leaked 1/2 reveals no tracer, so skipping the filter is safe
       in that direction too. */
  bool stale_ptrace_msg = (ptrace_msg != 0 &&
                           ptrace_msg != PTRACE_EVENTMSG_SYSCALL_ENTRY &&
                           ptrace_msg != PTRACE_EVENTMSG_SYSCALL_EXIT);

  LOGD("ptrace message: %lu (stale leak: %s)", ptrace_msg, stale_ptrace_msg ? "yes" : "no");

  struct user_regs_struct regs = { 0 };
  if (!get_regs(pid, &regs)) {
    LOGE("Failed to get regs after GOT break");

    ptrace_poke_uintptr(pid, libc_init_got_slot, libc_init_target);

    return false;
  }

  /* Restore valid __libc_init pointer to RELRO GOT slot via PTRACE_POKEDATA fallback */
  if (!ptrace_poke_uintptr(pid, libc_init_got_slot, libc_init_target)) {
    LOGE("Failed to restore __libc_init GOT slot");

    return false;
  }

  struct user_regs_struct backup;
  memcpy(&backup, &regs, sizeof(regs));

  char pid_str[11];
  snprintf(pid_str, sizeof(pid_str), "%d", pid);

  struct maps_info *map = parse_maps(pid_str);
  if (!map) {
    LOGE("Failed to parse remote maps after GOT break");

    backup.REG_IP = (long)libc_init_target;
    set_regs(pid, &backup);

    return false;
  }

  struct maps_info *local_map = parse_maps("self");
  if (!local_map) {
    LOGE("Failed to parse local maps");

    free_maps(map);

    backup.REG_IP = (long)libc_init_target;
    set_regs(pid, &backup);

    return false;
  }

  void *libc_return_addr = find_module_return_addr(map, "libc.so");
  /* FIX(ptracer-audit F7): with a NULL return address a crash at PC 0 inside the
           injector would compare equal to libc_return_addr and be reported as success. */
  if (!libc_return_addr) {
    LOGE("Failed to find libc.so non-exec mapping for return address");

    free_maps(local_map);
    free_maps(map);

    backup.REG_IP = (long)libc_init_target;
    set_regs(pid, &backup);

    return false;
  }

  uintptr_t remote_base = 0, injector_entry = 0;
  size_t remote_size = 0;
  bool use_anon_mem = false;

  if (!remote_csoloader_load_and_resolve_entry(pid, &regs, map, local_map, lib_path, &remote_base, &remote_size, &injector_entry, &use_anon_mem)) {
    LOGE("Remote CSOLoader mapping failed");

    free_maps(local_map);
    free_maps(map);

    /* FIX(ptracer-audit F1): restore the saved registers like the later failure paths do. */
    backup.REG_IP = (long)libc_init_target;
    set_regs(pid, &backup);

    return false;
  }

  free_maps(local_map);
  free_maps(map);

  uintptr_t remote_self_path = 0;
  size_t path_aligned = 0;
  if (!use_anon_mem && lib_path) {
    size_t path_len = strlen(lib_path) + 1;
    path_aligned = (path_len + 15) & ~(size_t)15;
    remote_self_path = (uintptr_t)regs.REG_SP - path_aligned;
    if (write_proc(pid, remote_self_path, lib_path, path_len) != (ssize_t)path_len) {
      LOGE("Failed to write self path string to remote stack");

      backup.REG_IP = (long)libc_init_target;
      set_regs(pid, &backup);

      return false;
    }
    regs.REG_SP = (long)remote_self_path;
  }

  /* INFO: bit 2 = stale ptrace_message, ask the injector to clear it. */
  long entry_flags = (is_tango ? 1L : 0L) | (use_anon_mem ? 2L : 0L) | (stale_ptrace_msg ? 4L : 0L);
  long args[4] = {
    (long)remote_base,
    (long)remote_size,
    entry_flags,
    (long)remote_self_path
  };
  uintptr_t entry_ret = remote_call(pid, &regs, injector_entry, (uintptr_t)libc_return_addr, args, 4);

  if (remote_self_path && path_aligned > 0) {
    void *zeros = calloc(1, path_aligned);
    if (zeros) {
      write_proc(pid, remote_self_path, zeros, path_aligned);
      free(zeros);
    }
  }

  bool injector_ok = false;
  #if defined(__arm__)
    injector_ok = (((uintptr_t)regs.REG_IP & ~1u) == ((uintptr_t)libc_return_addr & ~1u));
  #else
    injector_ok = ((uintptr_t)regs.REG_IP == (uintptr_t)libc_return_addr);
  #endif

  if (!injector_ok) {
    LOGE("injector entry faulted at %p", (void *)regs.REG_IP);

    backup.REG_IP = (long)libc_init_target;
    set_regs(pid, &backup);

    return false;
  }

  /* FIX(ptracer-audit F3 / injector-audit F7): reaching the return address only
       proves entry() returned. Check what it reported, and say so loudly when it
       did not finish, instead of logging a silent success. The injection path is
       kept as before (no new failure exit), so zygote starts either way. */
  uint32_t entry_status = (uint32_t)entry_ret;
  if (entry_status == ENTRY_STATUS_STAT_FAILED) {
    LOGE("injector entry failed: could not stat its own library, no hooks were installed in pid %d", pid);
  } else if (entry_status == ENTRY_STATUS_NO_DAEMON) {
    LOGE("injector entry finished, but ReZygiskd could not be notified (pid %d)", pid);
  } else if (entry_status != ENTRY_STATUS_OK) {
    LOGE("injector entry returned an unexpected status 0x%x in pid %d", entry_status, pid);
  }

  backup.REG_IP = (long)libc_init_target;
  if (!set_regs(pid, &backup)) return false;

  LOGD("injection complete, instruction pointer reset to __libc_init (%p)", (void *)libc_init_target);

  return true;
}

#define STOPPED_WITH(sig, event) (WIFSTOPPED(status) && WSTOPSIG(status) == (sig) && (status >> 16) == (event))
#define WAIT_OR_DIE wait_for_trace(pid, &status, __WALL);
#define CONT_OR_DIE                           \
  if (ptrace(PTRACE_CONT, pid, 0, 0) == -1) { \
    PLOGE("cont");                            \
                                              \
    return false;                             \
  }

bool trace_zygote(int pid, bool tango_flag) {
  LOGI("start tracing %d (tracer %d)", pid, getpid());

  /* INFO: Set value 0 to make compiler happy. */
  int status = 0;

  struct kernel_version version = parse_kversion();
  if (version.major > 3 || (version.major == 3 && version.minor >= 8)) {
    if (ptrace(PTRACE_SEIZE, pid, 0, PTRACE_O_EXITKILL | PTRACE_O_TRACESECCOMP) == -1) {
      PLOGE("seize for tango");

      return false;
    }

    WAIT_OR_DIE;
  } else {
    if (ptrace(PTRACE_SEIZE, pid, 0, 0) == -1) {
      PLOGE("seize");

      return false;
    }

    WAIT_OR_DIE;
  }

  kill(pid, SIGCONT);
  ptrace(PTRACE_SYSCALL, pid, 0, 0);

  int dummy;
  wait_for_ptrace_syscall_stop(pid, &dummy);

  uintptr_t libc_init_got_slot = 0, libc_init_resolved = 0;
  if (!wait_linker_ready(pid, &libc_init_resolved, &libc_init_got_slot)) {
    LOGE("Failed to wait for linker ready for injection");

    ptrace(PTRACE_DETACH, pid, 0, SIGCONT);

    return false;
  }

  LOGD("Resolved __libc_init at %p (GOT slot %p)", (void *)libc_init_resolved, (void *)libc_init_got_slot);

  if (STOPPED_WITH(SIGSTOP, PTRACE_EVENT_STOP)) {
    char *lib_path = "/data/adb/modules/rezygisk/lib" LP_SELECT("", "64") "/libzygisk.so";
    if (!inject_on_main(pid, lib_path, libc_init_resolved, libc_init_got_slot, tango_flag)) {
      LOGE("failed to inject");

      return false;
    }

    LOGD("inject done, continue process");
    if (kill(pid, SIGCONT)) {
      PLOGE("kill");

      return false;
    }

    CONT_OR_DIE
    WAIT_OR_DIE

    if (STOPPED_WITH(SIGTRAP, PTRACE_EVENT_STOP)) {
      CONT_OR_DIE
      WAIT_OR_DIE

      if (STOPPED_WITH(SIGCONT, 0)) {
        LOGD("received SIGCONT");

        /* INFO: Due to kernel bugs, fixed in 5.16+, ptrace_message (msg of
             PTRACE_GETEVENTMSG) may not represent the current state of
             the process. Because we set some options, which alters the
             ptrace_message, we need to call PTRACE_SYSCALL to reset the
             ptrace_message to 0, the default/normal state.
        */
        ptrace(PTRACE_SYSCALL, pid, 0, 0);

        WAIT_OR_DIE

        ptrace(PTRACE_DETACH, pid, 0, SIGCONT);
      }
    } else {
      char status_str[64];
      parse_status(status, status_str, sizeof(status_str));

      LOGE("Expected SIGTRAP (event: EVENT_STOP), found: %s", status_str);

      ptrace(PTRACE_DETACH, pid, 0, 0);

      return false;
    }
  } else {
    char status_str[64];
    parse_status(status, status_str, sizeof(status_str));

    LOGE("Expected SIGSTOP (event: EVENT_STOP), found: %s", status_str);

    ptrace(PTRACE_DETACH, pid, 0, 0);

    return false;
  }

  return true;
}
