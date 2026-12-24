# Historical builds for Mali-G615

These experimental builds share code with version 0.7, which was withdrawn following a kernel panic. Earlier builds have not been cleared of that risk. No stable build is currently available.

| Tag | Changes |
| --- | --- |
| [v0.5](https://github.com/qonturr/MalVK/releases/tag/v0.5) | Android frame release via exportable fences and BC texture counters |
| [v0.5.1](https://github.com/qonturr/MalVK/releases/tag/v0.5.1) | Per-process frame and error counters using a monotonic clock |
| [v0.6](https://github.com/qonturr/MalVK/releases/tag/v0.6) | Checks other fence slots before waiting. Optional Fast variant changes filtering |

## Source and attribution

MalVK builds on [Mesa](https://gitlab.freedesktop.org/mesa/mesa) and [zenithblue-oss/panvk-kbase-android](https://github.com/zenithblue-oss/panvk-kbase-android). See the [upstream notice](UPSTREAM-NOTICE.md), [Mesa copyright information](MESA-LICENSE.rst) and [license texts](licenses/). Original notices and per-file licenses apply. These are unofficial builds.

All three tags point to the archival documentation snapshot. Use the directory matching the tag. Each contains a standalone MalVK diff, packaging scripts, checksums and provenance. The original ZIP descriptions incorrectly say Mesa 26.3.1. The embedded driver identifies Mesa 26.3.0-devel, git 42fc825fca, patch level p0175. The archives retain their original bytes.

To reconstruct the driver source on Linux, start with the Mesa commit in SOURCE.json. Verify the release assets against SHA256SUMS.txt. Decompress kbase-p0175.patch.gz and apply it with git apply, then apply the matching malvk.patch once. For 0.6 Fast only, replace src/panfrost/vulkan/malvk_sampler.h with the contents of fast.h using LF line endings. Alternatively, run the archived patch.py from the patched Mesa tree instead of applying malvk.patch, adding --fast for 0.6 Fast.

The historical build.sh assumes the upstream Kbase build environment under /opt/mvk and Android NDK r28c. The scripts document the original build process. A byte-identical rebuild has not been verified.
