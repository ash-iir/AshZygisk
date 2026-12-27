#include "daemon.h"
#include "logging.h"
#include "misc.h"
#include "entry_status.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>

#include "hook.h"
#include "ptrace_clear.h"

#define ENTRY_FLAG_TANGO    (1 << 0)
#define ENTRY_FLAG_ANON_MEM (1 << 1)
#define ENTRY_FLAG_CLEAR_PTRACE_MSG (1 << 2)

__attribute__((visibility("default")))
/* FIX(ptracer-audit F3 / injector-audit F7): return a status to the tracer, which
     used to treat reaching the return address as success even when entry() had
     bailed out before installing any hook. */
uint32_t entry(void *addr, size_t size, int flags, const char *lib_path) {
  bool is_tango = (flags & ENTRY_FLAG_TANGO) != 0;
  bool is_anon_mem = (flags & ENTRY_FLAG_ANON_MEM) != 0;
  bool clear_ptrace_msg = (flags & ENTRY_FLAG_CLEAR_PTRACE_MSG) != 0;

  LOGD("ReZygisk%s library injected%s, version %s",
       is_tango ? " [TANGO]" : "",
       is_anon_mem ? " [ANON]" : "",
       ZKSU_VERSION);

  start_addr = addr;
  block_size = size;

  if (!is_anon_mem && lib_path && lib_path[0] != '\0') {
    struct stat self_stat;
    if (stat(lib_path, &self_stat) != 0) {
      PLOGE("Failed to stat self library");

      return ENTRY_STATUS_STAT_FAILED;
    }

    self_dev = self_stat.st_dev;
    self_ino = self_stat.st_ino;
    self_path = strdup(lib_path);
  } else {
    self_dev = 0;
    self_ino = 0;
    self_path = NULL;
  }

  LOGD("start plt hooking");
  hook_functions();

  if (clear_ptrace_msg) {
    LOGD("Stale ptrace_message detected, sending seccomp event");

    perform_ptrace_message_clear();
  }

  if (!rezygiskd_zygote_injected()) {
    LOGE("ReZygiskd is not running");

    /* INFO: Hooks are installed; only the daemon notification failed. */
    return ENTRY_STATUS_NO_DAEMON;
  }

  LOGD("Zygisk library execution done, addr: %p, size: %zu", addr, size);

  return ENTRY_STATUS_OK;
}
