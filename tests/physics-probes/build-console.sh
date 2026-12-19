#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 2 || ( "$1" != wiiu && "$1" != ps3 ) ||
      ( "$2" != jolt && "$2" != reactphysics3d ) ]]; then
  echo "Usage: $0 <wiiu|ps3> <jolt|reactphysics3d>" >&2
  exit 2
fi

platform=$1
physics=$2
repo_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
source_root=${PROTEUS_PHYSICS_SOURCE_DIR:-}
cmake_entry="$source_root/CMakeLists.txt"
if [[ "$physics" == jolt ]]; then cmake_entry="$source_root/Build/CMakeLists.txt"; fi
if [[ -z "$source_root" || ! -f "$cmake_entry" ]]; then
  echo "Set PROTEUS_PHYSICS_SOURCE_DIR to the selected upstream checkout" >&2
  exit 2
fi
build_root=${PROTEUS_PHYSICS_BUILD_ROOT:-/tmp/proteus-physics-probes}
workspace=${PROTEUS_PHYSICS_WORKSPACE:-"$build_root/workspace"}

cmake -S "$repo_root/tests/physics-probes" -B "$build_root/$platform-$physics" \
  -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$repo_root/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM="$platform" \
  -DPROTEUS_WORKSPACE="$workspace" \
  -DPROTEUS_PHYSICS="$physics" \
  -DPROTEUS_PHYSICS_SOURCE_DIR="$source_root" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build "$build_root/$platform-$physics" --target proteus-physics-consumer \
  --parallel "${PROTEUS_PHYSICS_JOBS:-2}"
