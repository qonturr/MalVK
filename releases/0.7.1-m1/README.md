# MalVK 0.7.1 Stability M1 · Auto3

Experimental ARM64 Mali Kbase build. This is the standard Auto3 package tested in Content Warning. No Fast filtering or forced BC Exact. No claim of a speedup or a fix for Silksong.

**Risk of hangs and reboots.** Testing 0.7 on a OnePlus Nord CE5 triggered a kernel panic. M1 changes synchronization but the initiating fault is unresolved. A user reported freezes and desktop artifacts on an iQOO Z10R with 0.6. Do not retry on affected phones. Avoid primary devices. Stop testing on any system-wide artifacts, reboot, hang or GPU fault.

## Changes and evidence

- Releases imported Android sync file duplicates on completion and replacement. The on-device EGL/Vulkan probe leaked 32 descriptors per 32 operations in three paths on Auto2. Auto3 stayed at 15 open descriptors across five scenarios of 2048 iterations each.
- Matches descriptor ring alias shareability to the source mapping and checks memory synchronization errors. The usual Android release path waits for completion before returning. This can reduce throughput.
- Adds game detection and conservative Vulkan memory budget hints. Applications may ignore them.
- OnePlus Nord CE5, GameHub 7.0.1 Beta, Content Warning menu at 1280×720. Auto3 measured 22.91 FPS and 11.59 FPS 1% low over 45 seconds. Historical 0.6 measured 24.62 and 13.16 under different thermal conditions. No long-session, iQOO or GameNative certification. [Russian results](RESULTS.md).

## Files

Download the driver ZIP from the release assets. Verify SHA-256 before importing in GameHub under Graphics → GPU driver → Local drivers. To roll back, select System driver. Automatic GitHub source archives are not driver ZIPs.

Start from the Mesa commit in [SOURCE.json](SOURCE.json). Decompress the release asset kbase-p0175.patch.gz and apply with git apply, then apply malvk.patch once. Use the upstream Android build profile and NDK listed in SOURCE.json. Place the resulting ARM64 library next to pack.py as libvulkan_freedreno.so and run python3 pack.py. Embedded dates may vary. The two source-dependent host tests expect Mesa at /opt/mvk/work/mesa and a configured Android build at /opt/mvk/build/android-bionic.

The fd_probe.c regression test uses EGL, GLESv2 and dl. Build with the Android NDK for aarch64 API 29. On a dedicated test device, invoke the probe with the library path and iteration count. Raw phone logs are not included.

Based on Mesa and zenithblue-oss/panvk-kbase-android. [Upstream notice](../../archive/UPSTREAM-NOTICE.md), [Mesa copyright](../../archive/MESA-LICENSE.rst), [licenses](../../archive/licenses/).
