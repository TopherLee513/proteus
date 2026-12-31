# Proteus Companion for Wii

The first Companion target is a read-only Wii diagnostics screen. It uses the
Wii's libogc console renderer over a red framebuffer and shows Engine/build
identity, Wii system values, network stack/IP/MAC information, and an explicit
desktop-session status. Press HOME to exit.

## Build

Install Proteus Engine for the Wii profile first. The Companion is a separate
Proteus Engine project and must use the same workspace and SDK profile:

```sh
cmake -S engine -B build/engine/wii \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=wii -DPROTEUS_WORKSPACE="$PWD/build/proteus-workspace" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/engine/wii --parallel 2
cmake --install build/engine/wii

cmake -S projects/proteus-companion-wii -B build/projects/proteus-companion-wii \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=wii -DPROTEUS_WORKSPACE="$PWD/build/proteus-workspace" \
  -DProteusEngine_DIR="$PWD/build/proteus-workspace/platforms/wii/lib/cmake/ProteusEngine" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/projects/proteus-companion-wii --parallel 2
cmake --install build/projects/proteus-companion-wii
```

The build produces `proteus-companion-wii.elf` and
`proteus-companion-wii.dol`; install places the DOL at `bin/boot.dol` in the
selected install prefix. Screen output, DHCP/network behavior, and the HOME
exit path still require emulator or hardware validation. The desktop
connection and telemetry session are a later slice; this first screen reports
the desktop session as disconnected.
