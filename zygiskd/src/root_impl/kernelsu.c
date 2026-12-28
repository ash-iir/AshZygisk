#include <string.h>
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdlib.h>

#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/system_properties.h>

#include "../utils.h"
#include "common.h"

#include "kernelsu.h"

const char *ksu_manager_pkgs[] = {
  "me.weishu.kernelsu",
  "com.rifsxd.ksunext",
};

/* INFO: It would be presumed it is a unsigned int,
           so we need to cast it to signed int to
           avoid any potential UB.
*/
#define KSU_INSTALL_MAGIC1 (int)0xDEADBEEF
#define KSU_INSTALL_MAGIC2 (int)0xCAFEBABE

#define CMD_GET_VERSION 2
#define CMD_UID_GRANTED_ROOT 12
#define CMD_UID_SHOULD_UMOUNT 13
#define CMD_GET_MANAGER_UID 16
#define CMD_HOOK_MODE 0xC0DEAD1A

struct ksu_uid_granted_root_cmd {
  uint32_t uid;
  uint8_t granted;
};

struct ksu_uid_should_umount_cmd {
  uint32_t uid;
  uint8_t should_umount;
};

struct ksu_get_manager_uid_cmd {
  uint32_t uid;
};

struct ksu_set_feature_cmd {
  uint32_t feature_id;
  uint64_t value;
};

struct ksu_get_hook_mode_cmd {
  char mode[16];
};

#define KSU_IOCTL_UID_GRANTED_ROOT _IOC(_IOC_READ|_IOC_WRITE, 'K', 8, 0)
#define KSU_IOCTL_UID_SHOULD_UMOUNT _IOC(_IOC_READ|_IOC_WRITE, 'K', 9, 0)
#define KSU_IOCTL_GET_MANAGER_UID _IOC(_IOC_READ, 'K', 10, 0)
#define KSU_IOCTL_SET_FEATURE _IOC(_IOC_WRITE, 'K', 14, 0)

/* INFO: KernelSU-Next specific */
#define KSU_IOCTL_GET_HOOK_MODE _IOC(_IOC_READ, 'K', 98, 0)

static enum kernelsu_variants variant = KOfficial;

static int ksu_fd = -1;

static bool supports_manager_uid_retrieval = false;
static bool ksu_uses_new_ksuctl = false;

void ksu_get_existence(struct root_impl_state *state) {
  char platform[PROP_VALUE_MAX];
  get_property("ro.board.platform", platform);

  /* INFO: On Waydroid, the SYS_reboot call will trigger a SIGSYS signal, resulting
             in the crash of ReZygiskd. To avoid that, read the platform property
             and not try to call KernelSU v3 interface, jumping to KernelSU v1
             interface which doesn't require the SYS_reboot call. */
  if (strcmp(platform, "waydroid") == 0)
    goto try_prctl;

  syscall(SYS_reboot, KSU_INSTALL_MAGIC1, KSU_INSTALL_MAGIC2, 0, (void *)&ksu_fd);
  if (ksu_fd == -1) {
    try_prctl:

    /* INFO: Perhaps it uses the old ksuctl interface */
    int reply_ok = 0;

    int version = 0;
    prctl(KSU_INSTALL_MAGIC1, CMD_GET_VERSION, &version, 0, &reply_ok);

    if (version == 0) state->state = Abnormal;
    else if (version >= MIN_KSU_VERSION) {
      /* INFO: Some custom kernels for custom ROMs have pre-installed KernelSU.
              Some users don't want to use KernelSU, but, for example, Magisk.
              This if allows this to happen, as it checks if "ksud" exists,
              which in case it doesn't, it won't be considered as supported. */
      if (access("/data/adb/ksu/bin/ksud", F_OK) == -1) {
        LOGW("KernelSU %d detected, but ksud not found.", version);

        state->state = Inexistent;

        return;
      }

      state->state = Supported;

      char mode[16] = { 0 };
      prctl(KSU_INSTALL_MAGIC1, CMD_HOOK_MODE, mode, NULL, &reply_ok);

      if (mode[0] != '\0') state->variant = KNext;
      else state->variant = KOfficial;

      variant = state->variant;

      /* INFO: CMD_GET_MANAGER_UID is a KernelSU Next feature, however we won't
                limit to KernelSU Next only in case other forks wish to implement
                it. */
      prctl(KSU_INSTALL_MAGIC1, CMD_GET_MANAGER_UID, NULL, NULL, &reply_ok);

      if (reply_ok == KSU_INSTALL_MAGIC1) {
        LOGI("KernelSU implementation supports CMD_GET_MANAGER_UID.\n");

        supports_manager_uid_retrieval = true;
      }
    }
    else if (version >= 1 && version <= MIN_KSU_VERSION - 1) state->state = TooOld;
    else state->state = Abnormal;

    return;
  }

  if (access("/data/adb/ksu/bin/ksud", F_OK) == -1) {
    LOGW("KernelSU (ioctl) detected, but ksud not found.");

    /* FIX: driver fd leaked when KSU is not selected (root_impl_cleanup only
            closes it for impl == KernelSU) */
    close(ksu_fd);
    ksu_fd = -1;

    state->state = Inexistent;

    return;
  }

  ksu_uses_new_ksuctl = true;

  struct ksu_get_hook_mode_cmd hook_mode_cmd = { 0 };
  ioctl(ksu_fd, KSU_IOCTL_GET_HOOK_MODE, &hook_mode_cmd);

  if (hook_mode_cmd.mode[0] != '\0') state->variant = KNext;
  else state->variant = KOfficial;

  state->state = Supported;
}

/* INFO: The process that turned kernel_umount off and must turn it back on. Forked
           children (companions, helpers) inherit the handlers below but must
           never restore it while the daemon is still alive. */
static pid_t kernel_umount_owner = 0;

static void ksu_restore_kernel_umount_raw(void) {
  if (kernel_umount_owner == 0 || getpid() != kernel_umount_owner || ksu_fd == -1) return;

  struct ksu_set_feature_cmd cmd = {
    .feature_id = 1, /* INFO: kernel_umount */
    .value = 1
  };

  /* INFO: ioctl is async-signal-safe, so this also runs from a fatal signal handler. */
  ioctl(ksu_fd, KSU_IOCTL_SET_FEATURE, &cmd);
  kernel_umount_owner = 0;
}

static void ksu_fatal_signal_handler(int sig) {
  ksu_restore_kernel_umount_raw();

  /* INFO: SA_RESETHAND put the default action back; re-raise so the process
           still dies (or dumps) exactly as it would have without us. */
  raise(sig);
}

static void ksu_install_restore_handlers(void) {
  static bool installed = false;
  if (installed) return;
  installed = true;

  /* INFO: A normal exit() path restores it through atexit, a crash or a kill
           signal through the handlers. Only SIGKILL cannot be caught; the
           monitor then starts a new daemon, which sets it again on start. */
  atexit(ksu_restore_kernel_umount_raw);

  struct sigaction sa = { 0 };
  sa.sa_handler = ksu_fatal_signal_handler;
  sa.sa_flags = (int)SA_RESETHAND;
  sigemptyset(&sa.sa_mask);

  const int sigs[] = { SIGSEGV, SIGBUS, SIGABRT, SIGILL, SIGFPE, SIGTERM, SIGHUP, SIGINT, SIGQUIT };
  for (size_t i = 0; i < sizeof(sigs) / sizeof(sigs[0]); i++) {
    struct sigaction old = { 0 };
    if (sigaction(sigs[i], NULL, &old) == 0 && old.sa_handler != SIG_DFL) continue;

    sigaction(sigs[i], &sa, NULL);
  }
}

#ifndef SYS_close_range
#define SYS_close_range 436
#endif

static void ksu_arm_umount_restorer(void) {
  static bool armed = false;
  if (armed || ksu_fd < 0) return;

  pid_t parent = getpid();
  pid_t child = fork();
  if (child < 0) {
    LOGW("Failed to fork KernelSU umount restorer: %s\n", strerror(errno));

    return;
  }
  if (child > 0) {
    armed = true;

    return;
  }

  /* SIGKILL cannot run the daemon's handler. This child waits for the daemon
     to disappear, then turns kernel_umount back on. _exit so atexit handlers
     copied by fork() do not run while the daemon is still alive. */
  const int caught[] = { SIGSEGV, SIGBUS, SIGABRT, SIGILL, SIGFPE, SIGTERM, SIGHUP, SIGINT, SIGQUIT };
  for (size_t i = 0; i < sizeof(caught) / sizeof(caught[0]); i++) signal(caught[i], SIG_DFL);

  int keep = ksu_fd;
  if (keep != 3) {
    if (dup2(ksu_fd, 3) == -1) _exit(1);
    keep = 3;
  }
  if (syscall(SYS_close_range, 4, ~0U, 0) != 0) {
    for (int fd = 4; fd < 256; fd++) close(fd);
  }

#ifdef SYS_pidfd_open
  int pfd = (int)syscall(SYS_pidfd_open, parent, 0);
#elif defined(__NR_pidfd_open)
  int pfd = (int)syscall(__NR_pidfd_open, parent, 0);
#else
  int pfd = -1;
#endif
  if (pfd >= 0) {
    struct pollfd p = { .fd = pfd, .events = POLLIN };
    while (poll(&p, 1, -1) < 0 && errno == EINTR) {}
  } else {
    while (kill(parent, 0) == 0 || errno != ESRCH) usleep(200000);
  }

  struct ksu_set_feature_cmd cmd = {
    .feature_id = 1,
    .value = 1
  };
  ioctl(keep, KSU_IOCTL_SET_FEATURE, &cmd);
  _exit(0);
}

void ksu_set_kernel_umount(bool enabled) {
  if (!ksu_uses_new_ksuctl || ksu_fd == -1) return;

  struct ksu_set_feature_cmd cmd = {
    .feature_id = 1, /* INFO: kernel_umount */
    .value = enabled ? 1 : 0
  };

  /* INFO: Tell KernelSU to not umount while ReZygiskd is alive, and restore its
            default behaviour when the daemon goes away. */
  if (ioctl(ksu_fd, KSU_IOCTL_SET_FEATURE, &cmd) == -1) {
    LOGW("Failed to ioctl KSU_IOCTL_SET_FEATURE (%s): %s\n", enabled ? "enable" : "disable", strerror(errno));

    return;
  }

  /* FIX(zygiskd-audit #5): kernel_umount was only turned back on by a clean exit,
       so a crashed daemon left it off for the rest of the boot. Remember who
       turned it off and restore it on any catchable exit. */
  if (!enabled) {
    kernel_umount_owner = getpid();
    ksu_install_restore_handlers();
    ksu_arm_umount_restorer();
  } else {
    kernel_umount_owner = 0;
  }
}

bool ksu_uid_granted_root(uid_t uid) {
  if (!ksu_uses_new_ksuctl) {
    bool granted = false;
    uint32_t result = 0;
    prctl(KSU_INSTALL_MAGIC1, CMD_UID_GRANTED_ROOT, uid, &granted, &result);

    if ((int)result != KSU_INSTALL_MAGIC1) return false;

    return granted;
  }

  struct ksu_uid_granted_root_cmd cmd = {
    .uid = uid,
    .granted = 0
  };

  if (ioctl(ksu_fd, KSU_IOCTL_UID_GRANTED_ROOT, &cmd) == -1) {
    LOGE("Failed to ioctl KSU_IOCTL_UID_GRANTED_ROOT: %s\n", strerror(errno));

    return false;
  }

  return cmd.granted;
}

bool ksu_uid_should_umount(uid_t uid) {
  if (!ksu_uses_new_ksuctl) {
    bool should_umount = false;
    uint32_t result = 0;
    prctl(KSU_INSTALL_MAGIC1, CMD_UID_SHOULD_UMOUNT, uid, &should_umount, &result);

    if ((int)result != KSU_INSTALL_MAGIC1) return false;

    return should_umount;
  }

  struct ksu_uid_should_umount_cmd cmd = {
    .uid = uid,
    .should_umount = 0
  };

  if (ioctl(ksu_fd, KSU_IOCTL_UID_SHOULD_UMOUNT, &cmd) == -1) {
    LOGE("Failed to ioctl KSU_IOCTL_UID_SHOULD_UMOUNT: %s\n", strerror(errno));

    return false;
  }

  return cmd.should_umount;
}

bool ksu_uid_is_manager(uid_t uid) {
  /* INFO: If the manager UID is set, we can use it to check if the UID
             is the manager UID, which is more reliable than checking
             the KSU manager data directory, as spoofed builds of
             KernelSU Next have different package names.
  */
  if (!ksu_uses_new_ksuctl) {
    if (supports_manager_uid_retrieval) {
      int reply_ok = 0;

      uid_t manager_uid = 0;
      prctl(KSU_INSTALL_MAGIC1, CMD_GET_MANAGER_UID, &manager_uid, NULL, &reply_ok);

      return APP_ID(uid) == APP_ID(manager_uid);
    }

    uid_t manager_uid = uid_from_pkg(ksu_manager_pkgs[variant]);
    if (!manager_uid) {
      LOGE("Failed to retrieve uid for %s", ksu_manager_pkgs[variant]);

      return false;
    }

    return APP_ID(uid) == manager_uid;
  }

  /* INFO: If it uses ioctl, it already has support to get manager UID operation */
  struct ksu_get_manager_uid_cmd cmd;
  if (ioctl(ksu_fd, KSU_IOCTL_GET_MANAGER_UID, &cmd) == -1) {
    LOGE("Failed to ioctl KSU_IOCTL_GET_MANAGER_UID: %s\n", strerror(errno));

    return false;
  }

  /* INFO: KernelSU's IOCTL command already returns the app_id. */
  return APP_ID(uid) == cmd.uid;
}

void ksu_cleanup(void) {
  if (ksu_fd != -1) {
    ksu_set_kernel_umount(true);

    close(ksu_fd);
    ksu_fd = -1;
  }
}
