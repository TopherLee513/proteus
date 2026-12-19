#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 1 || $# -gt 2 ]]; then
    echo "Usage: $0 {ppc-box2d|switch-bullet} [output-directory]" >&2
    exit 2
fi

mode=$1
output_dir=${2:-"${TMPDIR:-/tmp}/proteus-portlib-probes/${mode}"}
repo_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
mkdir -p "$output_dir"

case "$mode" in
    ppc-box2d)
        : "${DEVKITPRO:?Set DEVKITPRO to the devkitPro installation root}"
        compiler="${DEVKITPRO}/devkitPPC/bin/powerpc-eabi-g++"
        prefix="${DEVKITPRO}/portlibs/ppc"
        object="${output_dir}/box2d_consumer.o"
        linked="${output_dir}/box2d_consumer.linked.o"
        "$compiler" -std=gnu++17 -O2 -I"${prefix}/include" \
            -c "${repo_root}/tests/portlib-probes/box2d_consumer.cpp" -o "$object"
        "$compiler" -nostdlib -r "$object" "${prefix}/lib/libbox2d.a" -o "$linked"
        ;;
    ppc-ode)
        : "${DEVKITPRO:?Set DEVKITPRO to the devkitPro installation root}"
        compiler="${DEVKITPRO}/devkitPPC/bin/powerpc-eabi-g++"
        prefix="${DEVKITPRO}/portlibs/ppc"
        object="${output_dir}/ode_consumer.o"
        linked="${output_dir}/ode_consumer.linked.o"
        "$compiler" -std=gnu++17 -O2 -I"${prefix}/include" \
            -c "${repo_root}/tests/portlib-probes/ode_consumer.cpp" -o "$object"
        "$compiler" -nostdlib -r "$object" "${prefix}/lib/libode.a" -o "$linked"
        ;;
    switch-bullet)
        : "${DEVKITPRO:?Set DEVKITPRO to the devkitPro installation root}"
        compiler="${DEVKITPRO}/devkitA64/bin/aarch64-none-elf-g++"
        prefix="${DEVKITPRO}/portlibs/switch"
        object="${output_dir}/bullet_consumer.o"
        linked="${output_dir}/bullet_consumer.linked.o"
        "$compiler" -std=gnu++17 -O2 -I"${prefix}/include/bullet" \
            -c "${repo_root}/tests/portlib-probes/bullet_consumer.cpp" -o "$object"
        "$compiler" -nostdlib -r "$object" \
            "${prefix}/lib/libBulletDynamics.a" \
            "${prefix}/lib/libBulletCollision.a" \
            "${prefix}/lib/libLinearMath.a" -o "$linked"
        ;;
    *)
        echo "Unknown probe: $mode" >&2
        exit 2
        ;;
esac

echo "Compile/link probe succeeded: $linked"
