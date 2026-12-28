# Changelog

## v1.0.0 (706-cb89904-release)

- fix: loader bugs and rebrand the project to AshZygisk
- fix: silence release logcat and reclean zygote_next mounts

**Full Changelog**: https://github.com/ash-iir/AshZygisk/compare/v1.0.0-703-550c7cf...v1.0.0-706-cb89904


## v1.0.0 (703-550c7cf-release)

- fix(#3): pass the clean-namespace fd over SCM_RIGHTS (backward compatible)

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-700-709cdec...v1.0.0-703-550c7cf


## v1.0.0 (700-709cdec-release)

- fix(ptracer): F6 ignore syscall-stop markers in the stale-ptrace-message probe

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-699-f090a61...v1.0.0-700-709cdec


## v1.0.0 (699-f090a61-release)

- fix(injector): F4 skip ART page stash when the page is shared/memfd-backed

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-696-5ac26ac...v1.0.0-699-f090a61


## v1.0.0 (696-5ac26ac-release)

- fix(zygiskd): #9 drop the unused Mounted namespace cache on UpdateMountNamespace
- fix(loader): F9 retry waitpid on EINTR when reaping the mnt-ns helper

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-694-f2b2eec...v1.0.0-696-5ac26ac


## v1.0.0 (694-f2b2eec-release)

- fix(zygiskd): #8 keep storage/vold mounts shared when privatizing peer-group tail

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-692-bd4cb01...v1.0.0-694-f2b2eec


## v1.0.0 (692-bd4cb01-release)

- fix(injector): F5 robust ART-page backup reservation

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-690-41ded11...v1.0.0-692-bd4cb01


## v1.0.0 (690-41ded11-release)

- fix(injector): request CLOEXEC on received fds and reject truncated SCM_RIGHTS; downgrade seccomp-visible log

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-687-b5d45ef...v1.0.0-690-41ded11


## v1.0.0 (687-b5d45ef-release)

- monitor: pass pending signals on when detaching a child, and name unknown children in the log

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-686-671cb3e...v1.0.0-687-b5d45ef


## v1.0.0 (686-671cb3e-release)

- monitor: detach init at its first stop while stopping, so a busy init cannot keep it traced

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-684-6877fd0...v1.0.0-686-671cb3e


## v1.0.0 (684-6877fd0-release)

- injector: report entry status to the tracer and log a failed init

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-681-65d150b...v1.0.0-684-6877fd0


## v1.0.0 (681-65d150b-release)

- injector: still retry a failed module load after the unloader hook ran

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-680-f18837d...v1.0.0-681-65d150b


## v1.0.0 (680-f18837d-release)

- injector: keep libzygisk mapped when the early property_get unhook failed
- zygiskd-rs: start the Rust daemon port with the wire protocol and tests

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-675-e40a3fb...v1.0.0-680-f18837d


## v1.0.0 (675-e40a3fb-release)

- zygiskd: fix sign conversion in the kernel umount restore handler
- webui: translate the stealth settings, status labels and toasts; fall back to English per key
- hot install: stop writing monitor output to the install log
- installer: verify WebUI files and add the boot script only after all checks pass
- zygiskd: restore KernelSU kernel umount when the daemon crashes or is killed

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-668-b3e94b6...v1.0.0-675-e40a3fb


## v1.0.0 (668-b3e94b6-release)

- monitor: close inherited fds in the zygote_next helper and bound its wait

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-667-7e6a313...v1.0.0-668-b3e94b6


## v1.0.0 (667-7e6a313-release)

- monitor: track a pending init interrupt so a stop cannot race the auto-detach

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-663-ed86038...v1.0.0-667-7e6a313


## v1.0.0 (663-ed86038-release)

- zygiskd: treat the first app after a zygote restart as first started

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-661-d109d5f...v1.0.0-663-ed86038


## v1.0.0 (661-d109d5f-release)

- zygiskd: keep the clean mount namespace when one unmount fails

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-659-cd40758...v1.0.0-661-d109d5f


## v1.0.0 (659-cd40758-release)

- ptracer: restore zygote state on every injection failure path

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-658-5ca67bb...v1.0.0-659-cd40758


## v1.0.0 (658-5ca67bb-release)

- ptracer: harden GOT slot lookup, return address and remote call status

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-655-1429618...v1.0.0-658-5ca67bb


## v1.0.0 (655-1429618-release)

- webui: fix the empty language card and duplicate click handlers

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-653-22d8b74...v1.0.0-655-1429618


## v1.0.0 (653-22d8b74-release)

- injector: drop removed jni_hook_list_add call from the generator

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-652-2a850a4...v1.0.0-653-22d8b74


## v1.0.0 (652-2a850a4-release)

- webui: show the 64-bit zygote card when it is not injected

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-650-b0d5b58...v1.0.0-652-2a850a4


## v1.0.0 (650-b0d5b58-release)

- ptracer: inject a zygote that was already running when the monitor started

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-648-3883f23...v1.0.0-650-b0d5b58


## v1.0.0 (648-3883f23-release)

- ptracer: do not trust a stale injected state after zygote restarts

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-645-986b004...v1.0.0-648-3883f23


## v1.0.0 (645-986b004-release)

- module: enable stealth toggles by default on first install

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-643-a71c83a...v1.0.0-645-986b004


## v1.0.0 (643-a71c83a-release)

- ptracer: keep soft-reboot recovery armed after a daemon-reported injection

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-641-7d4252f...v1.0.0-643-a71c83a


## v1.0.0 (641-7d4252f-release)

- webui: remove the Duck Detector cleaner button from the home page

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-639-572cebe...v1.0.0-641-7d4252f


## v1.0.0 (639-572cebe-release)

- fix(monitor): report an already running zygote_next after restart

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-636-332904a...v1.0.0-639-572cebe


## v1.0.0 (636-332904a-release)

- fix(webui): escape module names and map them by id on the modules page

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-634-b7e7a24...v1.0.0-636-332904a


## v1.0.0 (634-b7e7a24-release)

- fix(webui): only remove known root artifacts in the detection cleaner
- fix(webui): log errors without passing their text through the shell

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-631-a4d2336...v1.0.0-634-b7e7a24


## v1.0.0 (631-a4d2336-release)

- fix(scripts): remove settings flags on uninstall
- fix(scripts): add the built-in Zygisk warning to module.prop only once
- fix(ptracer): stop status prefixes from stacking in module.prop on reload
- fix(ptracer): escape state.json strings and replace the file atomically

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-626-264d8b7...v1.0.0-631-a4d2336


## v1.0.0 (626-264d8b7-release)

- fix(ptracer): do not abort injection when the ptrace message cannot be read
- fix(injector): clear pending exception when RegisterNatives fails

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-624-83b8551...v1.0.0-626-264d8b7


## v1.0.0 (624-83b8551-release)

- fix(injector): skip NULL file paths in the ReopenFile hook

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-622-adeb8d2...v1.0.0-624-83b8551


## v1.0.0 (622-adeb8d2-release)

- fix(zygiskd): keep serving after transient accept errors and stalled peers

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-619-1c02d59...v1.0.0-622-adeb8d2


## v1.0.0 (619-1c02d59-release)

- fix(loader): remove temporary mount namespace debug logging

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-618-74bda70...v1.0.0-619-1c02d59


## v1.0.0 (618-74bda70-release)

- fix(zygiskd): validate process names before Magisk denylist query

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-615-f5d09a9...v1.0.0-618-74bda70


## v1.0.0 (615-f5d09a9-release)

- ci: sync update.json and changelog after every release

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-612-058e51f...v1.0.0-615-f5d09a9


## v1.0.0 (603-1934397-release)

**Full Changelog**: https://github.com/ash-iir/ReZygisk/compare/v1.0.0-602-13ea98f...v1.0.0-603-1934397

