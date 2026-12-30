<p align="center"><img src="assets/MalVK.png" width="460" alt="MalVK"></p>

**English** · [Русский](README.ru.md)

# MalVK

MalVK is an experimental Vulkan driver for Android devices with Mali GPUs. It aims to improve frame pacing and stability when running PC games in GameHub without root access or an unlocked bootloader. It builds on [Mesa PanVK](https://docs.mesa3d.org/drivers/panfrost.html) and [zenithblue-oss’s Android port for Mali Kbase](https://github.com/zenithblue-oss/panvk-kbase-android).

## Which build should I use?

Keep the system driver on your primary device. [R4 M1](releases/0.9.3-forge-r4/README.md) disables Async. R3 has reported GameHub crashes. R2 remains available for comparison.

| Version | Best use | Gameplay FPS | Compatibility checks | Device coverage |
| --- | --- | --- | --- | --- |
| [0.9.3 Forge R4](https://github.com/qonturr/MalVK/releases/tag/v0.9.3-forge-r4) | **Choose M1 for GameHub.** Experimental Auto reached the Brick Rigs and Content Warning menus via M1 | Unmeasured | ★★★☆☆ | ★☆☆☆☆ |
| [0.9.1 Forge R2](https://github.com/qonturr/MalVK/releases/tag/v0.9.1-forge-r2) | **Testing baseline.** Texture warmup, memory trimming and synchronous M1 release | Unmeasured | ★☆☆☆☆ | ★☆☆☆☆ |
| [0.9.2 Forge R3](https://github.com/qonturr/MalVK/releases/tag/v0.9.2-forge-r3) | **Experimental.** Async Android release on CPH2719 with Mali v11. Other models keep M1 | Unmeasured | ★★☆☆☆ | ★☆☆☆☆ |
| [0.7.1 Auto4 X11](https://github.com/qonturr/MalVK/releases/tag/v0.7.1-m1-x11) | **Reference build.** Minimal X11 Present 1.0 support. Silksong remains unverified | Unmeasured | ★★☆☆☆ | ★☆☆☆☆ |

**Reading the stars.** Stars measure completed checks. R3 earned its second star for a synchronization test. Reliability in games remains unknown.

- **Compatibility** earns one star per consecutive milestone — GPU readback, a separate synchronization test, correct presentation of a game frame, 30 minutes of gameplay and replication across multiple games.
- **Device coverage** earns one star per phone model with a successful hardware check, up to five. PC simulations are excluded.
- **Gameplay FPS** requires repeated runs of the same scene with matching settings. Menu FPS and driver return times are tracked separately.

[R2 tests](releases/0.9.1-forge-r2/README.md) · [R3 tests and fallback](releases/0.9.2-forge-r3/README.md) · [Auto4 tests](releases/0.7.1-m1-x11/README.md)

### Other builds and risks

| Versions | Status |
| --- | --- |
| 0.8 Relay, 0.8.1 Pulse, 0.8.2 Vector | Intermediate builds with host checks. Forge continues their work on waits, descriptors and command recording. No separate ZIPs here |
| **0.7** | **Do not run.** A kernel panic occurred during testing. The initial GPU fault remains unexplained |
| [0.5–0.6](archive/README.md) | Archived. Avoid these builds because they share code with 0.7. An iQOO Z10R user reported freezes and desktop artifacts with 0.6 |

Avoid devices that already showed system-wide artifacts. Stop on hangs, corruption or reboots and revert to the system driver. Download **MalVK-…-Mali.zip** from the release assets, verify SHA-256 and import the intact ZIP.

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

Builds and checksums are available in [Releases](https://github.com/qonturr/MalVK/releases). When filing an [issue](https://github.com/qonturr/MalVK/issues), include your device model, OS, GameHub version, driver version, game and symptoms. Stop testing if the device reboots. Keep full Android bug reports, account details and keys private.
