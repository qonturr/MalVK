<p align="center"><img src="assets/MalVK.png" width="460" alt="MalVK"></p>

**English** · [Русский](README.ru.md)

# MalVK

MalVK is an experimental Vulkan driver for Android devices with Mali GPUs. It aims to improve frame pacing and stability when running PC games in GameHub without root access or an unlocked bootloader. It builds on [Mesa PanVK](https://docs.mesa3d.org/drivers/panfrost.html) and [zenithblue-oss’s Android port for Mali Kbase](https://github.com/zenithblue-oss/panvk-kbase-android).

**[0.7.1 Stability M1 Auto4 X11 · experimental pre-release](https://github.com/qonturr/MalVK/releases/tag/v0.7.1-m1-x11)** adds compatibility with minimal X11 Present 1.0 servers. Silksong is unverified. No stable release yet. Version 0.7 caused a kernel panic during testing. The initial GPU fault remains unexplained. A user reported freezes and desktop artifacts on an iQOO Z10R with 0.6. Avoid testing on affected or primary phones. [Results and limitations](releases/0.7.1-m1-x11/README.md)

[Historical pre-releases](archive/README.md) include 0.5, 0.5.1 and 0.6. They share code with 0.7 and may also carry a reboot risk.

## Test device

| Component | Configuration |
| --- | --- |
| Phone | OnePlus Nord CE5, 8 GB RAM |
| SoC and GPU | Dimensity 8350 Apex, Mali-G615 |
| OS | OxygenOS 16.0.5 |
| GameHub | 7.0.1 Beta |

## Early results

We measured the Content Warning main menu at 1280×720 with frame generation off. Each build had one run of about 35 seconds using Android SurfaceFlinger timestamps.

| Build | Average FPS | 1% low |
| --- | ---: | ---: |
| 0.5.1 | 24.83 | 11.48 |
| 0.6 | 24.62 | 13.16 |

These numbers cover the menu only. Assessing stability during gameplay requires longer, repeated runs.

## Releases and feedback

Verified builds and checksums will appear in [Releases](https://github.com/qonturr/MalVK/releases). When filing an [issue](https://github.com/qonturr/MalVK/issues), include your device model, OS, GameHub version, driver version, game and symptoms. Stop testing if the device reboots. Keep full Android bug reports, account details and keys private.
