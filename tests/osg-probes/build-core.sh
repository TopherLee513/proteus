#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
  echo "Usage: $0 <linux|android|gamecube|wii|wiiu|ps3>" >&2
  exit 2
fi

platform=$1
case "$platform" in
  linux|android|gamecube|wii|wiiu|ps3) ;;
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
  -DOSG_WINDOWING_SYSTEM=None
  -DOSG_GL1_AVAILABLE=OFF
  -DOSG_GL2_AVAILABLE=OFF
  -DOSG_GL3_AVAILABLE=OFF
  -DOSG_GLES1_AVAILABLE=OFF
  -DOSG_GLES2_AVAILABLE=OFF
  -DOSG_GLES3_AVAILABLE=OFF
)

if [[ -n "${PROTEUS_SDK_ROOT:-}" ]]; then
  args+=("-DPROTEUS_SDK_ROOT=$PROTEUS_SDK_ROOT")
fi
if [[ "$platform" == android ]]; then
  args+=(-DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24)
fi

cmake "${args[@]}"
cmake --build "$build_dir" --target osg --parallel "$jobs"
