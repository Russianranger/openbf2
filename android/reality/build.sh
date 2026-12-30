#!/usr/bin/env bash
# [CHOSEN, not recovered] A second Android client built in an independent checkout.
# See docs/android-thor/REALITY.md. Pass an empty work path or the previous build's work path.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
: "${ANDROID_NDK_HOME:?Set ANDROID_NDK_HOME}"
work=$(realpath -m "${1:?Pass a dedicated build directory}")
jobs=${CMAKE_BUILD_PARALLEL_LEVEL:-6}
port=3a511adef3a0c11e5f3fc9bc5001d7f216fe828d
base=2445d0c0fa28432aa65a7d7a51b98e2c447bdb3a
headers=${SPIRV_INCLUDE:-/usr/include/spirv}
test -f "$headers/unified1/spirv.h"
if [[ ! -d "$work/.git" ]]; then
    git init "$work"
    git -C "$work" fetch --depth=1 https://github.com/sami16kazah/open-bf2-android.git "$port"
    git -C "$work" checkout --detach FETCH_HEAD
fi
cd "$work"
test "$(git rev-parse HEAD)" = "$port"
git diff --quiet HEAD --ignore-submodules
git submodule update --init --depth=1 engine
test "$(git -C engine rev-parse HEAD)" = "$base"
if git -C engine apply --check ../patches/0001-gles-native-device.patch 2>/dev/null; then
    git -C engine apply ../patches/0001-gles-native-device.patch
else
    git -C engine apply --check --reverse --exclude=Code/BF2/Game/GameLogic/ServerGameLogic.cpp \
        ../patches/0001-gles-native-device.patch
    python3 "$here/native/prepare.py" engine --check-spawn-patch
fi
# The Android host must never resolve PR's plugin to the BF2 ABI or vice versa.
if ! grep -q 'aiDll = "pr_ai.so";' engine/Code/BF2/Game/Main/BF2Engine.cpp; then
    sed -i 's/aiDll = "aidll.so";/aiDll = "pr_ai.so";/' engine/Code/BF2/Game/Main/BF2Engine.cpp
fi
if ! grep -q 'OUTPUT_NAME pr_ai$' engine/CMakeLists.txt; then
    sed -i 's/OUTPUT_NAME aidll$/OUTPUT_NAME pr_ai/' engine/CMakeLists.txt
fi
grep -q 'aiDll = "pr_ai.so";' engine/Code/BF2/Game/Main/BF2Engine.cpp
python3 "$here/native/prepare.py" engine

# Run the pinned container recipe on a Linux NDK host. Keep its dependency
# checksums, CMake switches and shader patches, without building the donor APK.
bash tools/fetch_deps.sh
mkdir -p out/android
sed -n '11,17p;19,74p' tools/build_android_deps.sh |
    sed -e "s|/w/|$work/|g" -e "s|/usr/include/spirv|$headers|g" -e "s/J=\$(nproc)/J=$jobs/" >out/android/thor-deps.sh
bash out/android/thor-deps.sh
if [[ ! -d out/deps/dxvk ]]; then
    mkdir -p out/deps/dxvk
    tar -xzf deps/dxvk-native-3.1.1-steamrt-sniper.tar.gz -C out/deps/dxvk
fi
export PKG_CONFIG_LIBDIR="$work/out/android/prefix/lib/pkgconfig"
toolchain="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64"
zlib=$toolchain/sysroot/usr/lib/aarch64-linux-android/28/libz.so
sed -n '21,43p;45p' tools/build_apk.sh |
    sed -e "s|/w/|$work/|g" -e "s/J=\$(nproc)/J=$jobs/" \
        -e 's/engine-pr bf2_client /engine-pr "bf2_client bf2_aidll" /' \
        -e "s|-DOPENSSL_ROOT_DIR=|-DZLIB_LIBRARY_RELEASE=$zlib -DOPENSSL_ROOT_DIR=|" \
        -e 's|-DCMAKE_BUILD_TYPE=RelWithDebInfo |-DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DCMAKE_C_FLAGS_RELEASE="-O1 -DNDEBUG" |' >out/android/thor-client.sh
bash out/android/thor-client.sh
pr=out/android/engine-pr
mkdir -p out/thor/lib
for image in "$pr/libbf2_client_pr.so" "$pr/bin_linux/libdice_py27.so" "$pr/bin_linux/libpr_ai.so"; do
    "$toolchain/bin/llvm-strip" --strip-unneeded -o "out/thor/lib/${image##*/}" "$image"
done
python3 "$here/stage.py" "$work"
