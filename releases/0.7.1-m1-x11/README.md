# MalVK 0.7.1 Stability M1 · Auto4 X11

Experimental ARM64 release for Android Mali Kbase. **Avoid primary devices and phones that have shown system-wide artifacts.** A kernel panic occurred on 0.7. Its initial GPU fault remains unexplained. Stop at a hang, reboot or system-wide corruption. Silksong and iQOO Z10R remain unverified.

## Compatibility

The [GameNative Present handler](https://github.com/utkarshdalal/GameNative/blob/bc02ebd0c445cce8c9f1563de0880629c1f074af/app/src/main/java/com/winlator/xserver/extensions/PresentExtension.java) reports Present 1.0 and implements QueryVersion, PresentPixmap and SelectInput. The Mesa X11 path now skips QueryCapabilities on 1.0 and uses a zero capabilities mask there. Present 1.1 and later retain the query. A missing version response no longer causes a null dereference in Present or XFixes negotiation.

The X11 major opcode alone does not identify a subrequest or the client responsible. This patch cannot alter requests sent independently by Wine or another wrapper. The diagnostic marker MalVK Auto4 X11 Present indicates that the basic path was selected. No performance claim.

## Validation

Run python3 test_present.py with the patched wsi_common_x11.c path. It compiles Mesa negotiation branches with a counting XCB stub. All eight cases passed, including absent extensions and missing replies. On a OnePlus Nord CE5 the standard binary passed GPU readback and native sync file regression tests. No end-to-end GameNative session was run. [Russian results](RESULTS.md).

## Installation and source

Verify SHA-256 for the Auto4 X11 driver ZIP in release assets. Import the intact ZIP through the local GPU driver picker. Select the system driver to roll back. GitHub source archives are not installable drivers.

Apply the decompressed kbase-p0175.patch.gz to the Mesa base revision in SOURCE.json, then apply malvk.patch once. Use the Android profile and NDK in SOURCE.json and run pack.py next to the resulting library named libvulkan_freedreno.so. Embedded dates may differ. Based on Mesa and zenithblue-oss/panvk-kbase-android. [Notices](../../archive/UPSTREAM-NOTICE.md), [Mesa copyright](../../archive/MESA-LICENSE.rst), [licenses](../../archive/licenses/).
