#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 1 || $# -gt 2 || ( "$1" != wiiu && "$1" != ps3 ) ||
      ( $# -eq 2 && "$2" != flecs && "$2" != entt && "$2" != all ) ]]; then
  echo "Usage: $0 <wiiu|ps3> [flecs|entt|all]" >&2
  exit 2
fi

platform=$1
repo_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
probe_source="$repo_root/tests/ecs-probes"
source_root=${PROTEUS_ECS_SOURCE_ROOT:-/tmp/proteus-ecs-sources}
build_root=${PROTEUS_ECS_BUILD_ROOT:-/tmp/proteus-ecs-builds}
workspace=${PROTEUS_ECS_WORKSPACE:-"$build_root/workspace"}
flecs_source=${FLECS_SOURCE_DIR:-"$source_root/flecs-v4.2.0"}
entt_source=${ENTT_SOURCE_DIR:-"$source_root/entt-v3.14.0"}

cmake -S "$probe_source" -B "$build_root/$platform" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$repo_root/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM="$platform" \
  -DPROTEUS_WORKSPACE="$workspace" \
  -DFLECS_SOURCE_DIR="$flecs_source" \
  -DENTT_SOURCE_DIR="$entt_source" \
  -DCMAKE_BUILD_TYPE=Release

selection=${2:-all}
if [[ "$selection" == all ]]; then
  cmake --build "$build_root/$platform" --parallel "${PROTEUS_ECS_JOBS:-2}"
else
  cmake --build "$build_root/$platform" --target "probe-$selection-consumer" \
    --parallel "${PROTEUS_ECS_JOBS:-2}"
fi
