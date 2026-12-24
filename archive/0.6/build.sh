#!/bin/bash
set -euo pipefail
export PATH=/usr/lib/llvm-15/bin:/usr/local/bin:/usr/bin:/bin:/usr/sbin
export PANVK_JOBS=6
project=$(cd "$(dirname "$0")" && pwd)
cd /opt/mvk/work/mesa
python3 "$project/patch.py" "$@"
git diff --check
cd /opt/mvk
scripts/build-android.sh --profile g615-v11-csf --ndk /opt/android-ndk-r28c
cp dist/android-g615-v11-csf/libvulkan_panfrost.so "$project/libvulkan_freedreno.so"