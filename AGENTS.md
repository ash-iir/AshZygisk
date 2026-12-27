# AI / Contributor Rules for `ash-iir/ReZygisk`

These rules apply to every automated agent (and human) working on this fork.
The full, always-current rules live in the maintainer's private docs (`ai-rules.md`); this file is the short public version.

## Branches, PRs and releases
- **Work on `main` only.** No feature/fix/side branches and **no pull requests**, not on this fork and not upstream.
- Commit every finished change straight to `main`, fast-forward only. **Never rewrite or force-push `main`.**
- Upstream sync: merge `PerformanC/ReZygisk` `main` into this fork's `main`, keeping the fork's features, then
  fast-forward `main`.
- Submodule `loader/src/external/csoloader` tracks `ash-iir/CSOLoader` `main`; a submodule commit must be on that
  `main` before this repo points to it.
- **All builds run on GitHub Actions.** No local NDK builds, never ship a locally built zip.
- `trusted_ci.yml` builds every push to `main` and publishes the release (`v1.0.0-<versionCode>-<shortsha>`).
  Check the run for each pushed SHA; if it is red, fix it with a follow-up commit right away.
- Docs-only commits may use `[skip ci]` so they do not publish a release.

## Repo contents
- This repo holds only what builds and ships the module: code, CI, module scripts, WebUI, translations, README,
  CHANGELOG, LICENSE. No AI handoffs, worklogs, QA reports, test logs or device scripts.

## Public text
- Commit messages, CHANGELOG, release notes and UI strings: short, simple, professional, only what changed for users.
- No personal, device, test-setup or AI/process details in any public text. Issue numbers (e.g. `#415`) are fine.
- Never describe a feature as "like X" or "X-style"; describe it on its own terms.

## Engineering
- C sources are C11; keep `-Wall -Wextra` clean and `cppcheck` green.
- No compromise: every change keeps performance, stability, features and stealth at least as good as before.
- Be honest: anything not verified on a real device is marked "not device-tested".
- Never ship a change that can bootloop or crash zygote without a reviewed on-device test path.

## Duck Detector scope (honest)
- **init-ptrace (Zygisk finding)** is ReZygisk's core mechanism and is unsolved upstream (#415).
  Mitigation: `auto_detach_init` toggle.
- **`ksud` in `/data/local/tmp` (Native Root finding)** is a KernelSU artifact, not produced by ReZygisk.
- **Mount divergence** is mostly KernelSU; ReZygisk only shapes the clean namespace.
- A ReZygisk-only release **cannot be guaranteed** to make the scanner show zero detections. Do not claim otherwise.

## Stealth toggles (daemon-honoured)
- `/data/adb/rezygisk_auto_detach_init` — detach init to clear its TracerPid.
- `/data/adb/rezygisk_anon_mem` — anonymous-memory loader.
- `/data/adb/rezygisk_clean_app_mns` — clean app mount namespace.

## WebUI "Remove Duck Detections"
- Home page button (`webroot/js/pages/home/`) runs a **best-effort** cleanup via the manager `exec` bridge: enables
  the toggles above, wipes known temp-root artifacts from `/data/local/tmp`, and asks the daemon to rebuild a clean
  mount view. It performs real actions but is **not** a guarantee of a clean scan. Keep the copy honest.
