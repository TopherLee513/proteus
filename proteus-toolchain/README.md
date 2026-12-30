# Proteus Toolchain

Proteus Toolchain is a standalone CMake toolchain bundle. It has no Manager or
Engine build dependency and downloads nothing during toolchain evaluation.
Select `PROTEUS_PLATFORM` explicitly. SDK discovery uses `PROTEUS_SDK_ROOT`,
`PROTEUS_SDK_TOOLCHAIN`, and platform variables such as `DEVKITPRO`, `PS3DEV`,
`VITASDK`, or Android NDK variables. It includes an existing SDK-provided CMake
toolchain when one is available.

## Configure and install

```sh
cmake -S . -B build/toolchain -DCMAKE_INSTALL_PREFIX="$HOME/.local/proteus-toolchain"
cmake --build build/toolchain
cmake --install build/toolchain
```

Use the installed dispatcher with an independent CMake project:

```sh
cmake -S /path/to/project -B build/wiiu \
  -DCMAKE_TOOLCHAIN_FILE="$HOME/.local/proteus-toolchain/share/proteus-toolchain/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=wiiu -DPROTEUS_WORKSPACE="$HOME/.local/proteus"
```

Use a fresh binary directory when changing platform, compiler, ABI, or SDK.
Path discovery is not proof of a working SDK; record configure, compile, and
link evidence separately. SDK acquisition and updates belong to the SDK
Manager, not CMake toolchain evaluation.

This directory remains in the Proteus source repository during the extraction
period. It is independently configureable and installable; no separate GitHub
repository or release workflow has been created yet.
