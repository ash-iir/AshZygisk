# AshZygisk

[Español(Argentina)](/READMEs/README_es-AR.md)|[Bahasa Indonesia](/READMEs/README_id-ID.md)|[Português Brasileiro](/READMEs/README_pt-BR.md)|[Українська](/READMEs/README_uk-UA.md)|[Tiếng Việt](/READMEs/README_vi-VN.md)|[فارسی](/READMEs/README_fa-IR.md)|[简体中文](/READMEs/README_zh-CN.md)

AshZygisk is Ash's build of a standalone Zygisk implementation for KernelSU, APatch and Magisk. The code comes from ReZygisk, a Zygisk Next fork rewritten in C: smaller binaries, and a custom linker so the normal path does not use the system linker.

The on-device module id stays `rezygisk`. Flashing an update replaces the module you already have. It does not install a second copy.

## Why?

This repository is maintained by [Ash](https://github.com/ash-iir). Upstream ReZygisk was published so the Zygisk loader could be audited. This tree keeps that code open and continues the fixes here.

## Advantages

- FOSS (Forever)

## Dependencies

| Tool            | Description                            |
|-----------------|----------------------------------------|
| `Android NDK`   | Native Development Kit for Android     |

### C Dependencies

| Dependency  | Description                   |
|-------------|-------------------------------|
| `PLTI`      | Simple PLT Hook for Android   |
| `CSOLoader` | SOTA Linux custom linker      |

## Installation

### 1. Select the right zip

The selection of the build/zip is important, as it will determine how hidden and stable AshZygisk will be. This, however, is not a hard task:

- `release` should be the one chosen for most cases, it removes app-level logging and offers more optimized binaries.
- `debug`, however, offers the opposite, with heavy logging and no optimizations, For this reason, **you should only use it for debugging purposes** and **when obtaining logs for creating an Issue**.

As for branches, you should always use the `main` branch, unless told otherwise by the developers, or if you want to test upcoming features and are aware of the risks involved.

### 2. Flash the zip

After choosing the right build, you should flash it using your current root manager, like Magisk or KernelSU. You can do this by going to the `Modules` section of your root manager and selecting the zip you downloaded.

After flashing, check the installation logs to ensure there are no errors, and if everything is fine, you can reboot your device.

> [!WARNING]
> Magisk users should disable built-in Zygisk, as it will conflict with AshZygisk. This can be done by going to the `Settings` section of Magisk and disabling the `Zygisk` option.

### 3. Verify the installation

After rebooting, you can verify if AshZygisk is working properly by checking the module description in the `Modules` section of your root manager. The description should indicate that the necessary daemons are running. For example, if your environment supports both 64-bit and 32-bit, it should look similar to this: `[Monitor: ✅, AshZygisk 64-bit: ✅, AshZygisk 32-bit: ✅] Standalone implementation of Zygisk.` With stealth on, the monitor shows `✅(detached)`.

## Stealth

Stealth is on by default. On the first install AshZygisk turns on these options, and your later choices are kept across updates:

- `/data/adb/rezygisk_auto_detach_init` — stop tracing `init` once every zygote is injected. Modules keep loading after a soft reboot.
- `/data/adb/rezygisk_anon_mem` — load from anonymous memory.
- `/data/adb/rezygisk_clean_app_mns` — give apps a clean mount namespace.
- `/data/adb/rezygisk_clean_zygote_next` — clean the mount view of `zygote_next`.

Release builds do not write logcat. With the zygote_next toggle on, cleanup runs again after boot so module binds that show up later (`/adb/modules/...`) are removed from that namespace too. A debug build still logs and will light up a logcat scan.

Delete a file to turn that option off. The WebUI home page shows the live state of each one.

### Modules after a soft reboot

If AshZygisk's monitor starts while a zygote it did not inject is already running, it restarts that zygote once, a few seconds after starting, so modules load again in new apps. This is a quick soft restart of the Android UI. To turn it off, create `/data/adb/rezygisk_no_self_heal`; modules then come back on the next reboot. No module can promise a clean result in every detector; root-manager artifacts are outside AshZygisk's control.

## Translation

There are currently two different ways to contribute translations for AshZygisk:

- For translations of the README, you can create a new file in the `READMEs` folder, following the naming convention of `README_<language>.md`, where `<language>` is the language code (e.g., `README_pt-BR.md` for Brazilian Portuguese), and open a pull request to the `main` branch with your changes.
- For translations of the AshZygisk WebUI, you should first contribute to our [Crowdin](https://crowdin.com/project/rezygisk). Once approved retrieve the `.json` file from there and open a pull request with your changes -- adding the `.json` file to the `webroot/lang` folder and your credits to the `TRANSLATOR.md` file, in alphabetic order.

## Support

Questions and bug reports go on this repository: [ash-iir/AshZygisk](https://github.com/ash-iir/AshZygisk/issues).

## Contribution

Open a pull request against `main`. Keep the change small and match the style of the file you touch.

## License

AshZygisk is licensed under [AGPL 3.0](./LICENSE). You can read more about it on [Open Source Initiative](https://opensource.org/licenses/AGPL-3.0).
