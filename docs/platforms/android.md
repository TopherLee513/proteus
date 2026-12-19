# Android Engine build

The Android preset targets `arm64-v8a` / API 24. It uses the NDK CMake
toolchain discovered from `ANDROID_NDK_ROOT` (or the supported NDK aliases).
SDL2 and JsonCpp are optional Engine dependencies; they must be built for the
same ABI and installed into the Proteus Android workspace overlay. Do not use
the host SDL2 or JsonCpp libraries in an Android build.

## Build SDL2 into the workspace overlay

Use a reviewed SDL2 2.32.0 checkout at commit
`7a44b1ab002cee6efa56d3b4c0e146b7fbaed80b`. Set `SDL2_SOURCE` to that checkout
and run from the Proteus repository root:

```sh
workspace="$PWD/build/proteus-workspace"
overlay="$workspace/platforms/android"

cmake -S "$SDL2_SOURCE" -B build/deps/android-sdl2 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=android \
  -DPROTEUS_WORKSPACE="$workspace" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$overlay" \
  -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TESTS=OFF
cmake --build build/deps/android-sdl2 --parallel 2
cmake --install build/deps/android-sdl2
```

This creates a static SDL2 archive and headers under the workspace overlay.
The recipe catalog records the source pin and verified profile, but the
Workbench does not yet execute portlib recipes transactionally.

## Build Proteus Engine with SDL2 and scene JSON

Set `JSONCPP_SOURCE` to a reviewed JsonCpp 1.9.6 checkout, then configure and
build the Engine:

```sh
cmake --preset android-arm64 \
  -DPROTEUS_JSONCPP_SOURCE_DIR="$JSONCPP_SOURCE" \
  -DPROTEUS_ENGINE_ENABLE_GLTF=OFF \
  -DPROTEUS_ENGINE_BUILD_EXAMPLES=OFF
cmake --build build/engine/android-arm64 --parallel 2
cmake --install build/engine/android-arm64 \
  --prefix "$PWD/build/proteus-workspace/platforms/android"
```

The local verification used NDK r30 / Clang 21.0.0 and successfully built the
Engine SDL2 bridge, threading, filesystem, graphics facade, UI, and JsonCpp
scene loader. Its installed C-only threading consumer linked as an AArch64
Android ELF. The executable was not run. SDL2_image, SDL2_mixer, SDL2_ttf,
SDL2_net, APK packaging, SDL's Java Android project integration, device
execution, and NDK sensor behavior remain unverified in this workflow.
