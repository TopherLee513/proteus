#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
  echo "Usage: $0 <linux|android|gamecube|wii|wiiu|ps3|ps4|psp|vita|xbox|xbox360-libxenon|xbox360-xsdk|switch|3ds|ps2|dreamcast|windows>" >&2
  exit 2
fi

platform=$1
case "$platform" in
  linux|android|gamecube|wii|wiiu|ps3|ps4|psp|vita|xbox|xbox360-libxenon|xbox360-xsdk|switch|3ds|ps2|dreamcast|windows) ;;
  *) echo "Unsupported OSG probe profile: $platform" >&2; exit 2 ;;
esac

repo_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
source_dir=${PROTEUS_OSG_SOURCE_DIR:-}
if [[ -z "$source_dir" || ! -f "$source_dir/CMakeLists.txt" ]]; then
  echo "Set PROTEUS_OSG_SOURCE_DIR to an OpenSceneGraph source checkout" >&2
  exit 2
fi

build_root=${PROTEUS_OSG_BUILD_ROOT:-"$repo_root/build/osg"}
build_dir="$build_root/$platform"
workspace=${PROTEUS_OSG_WORKSPACE:-"$build_root/workspace"}
jobs=${PROTEUS_OSG_JOBS:-2}
build_target=${PROTEUS_OSG_BUILD_TARGET:-osg}
toolchain="$repo_root/cmake/toolchains/Proteus.cmake"

args=(
  -S "$source_dir" -B "$build_dir" -G Ninja
  "-DCMAKE_TOOLCHAIN_FILE=$toolchain"
  "-DPROTEUS_PLATFORM=$platform"
  "-DPROTEUS_WORKSPACE=$workspace"
  "-DCMAKE_BUILD_TYPE=Release"
  -DCMAKE_CXX_FLAGS_RELEASE=-O0
  -DDYNAMIC_OPENSCENEGRAPH=OFF
  -DDYNAMIC_OPENTHREADS=OFF
  -DBUILD_OSG_APPLICATIONS=OFF
  -DBUILD_OSG_EXAMPLES=OFF
  -DBUILD_OSG_PLUGINS=OFF
  -DBUILD_DOCUMENTATION=OFF
  -DBUILD_OSG_PACKAGES=OFF
  -DBUILD_OSG_DEPRECATED_SERIALIZERS=OFF
  -DOSG_WINDOWING_SYSTEM=None
)

if [[ -n "${PROTEUS_SDK_ROOT:-}" ]]; then
  args+=("-DPROTEUS_SDK_ROOT=$PROTEUS_SDK_ROOT")
fi
case "$platform" in
  linux|android) ;;
  *) args+=(-DOPENTHREADS_ATOMIC_USE_MUTEX=ON) ;;
esac
if [[ "$platform" == android ]]; then
  args+=(
    -DANDROID_ABI=arm64-v8a
    -DANDROID_PLATFORM=android-24
    -DOPENGL_PROFILE=GLES2
    -DOSG_GLES2_AVAILABLE=ON
  )
else
  args+=(-DOPENGL_PROFILE=GL2)
fi

cmake "${args[@]}"
cmake --build "$build_dir" --target "$build_target" --parallel "$jobs"
