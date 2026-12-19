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

## Build SDL2_image with PNG/JPEG support

Use SDL2_image 2.8.4 at commit
`4641fd73853a60a448a2f352a865633bec6140e8`, with SDL2 already installed in
the overlay. Set `SDL2_IMAGE_SOURCE` to the reviewed checkout:

```sh
cmake -S "$SDL2_IMAGE_SOURCE" -B build/deps/android-sdl2-image -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=android \
  -DPROTEUS_WORKSPACE="$workspace" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$overlay" \
  -DCMAKE_PREFIX_PATH="$overlay" -DBUILD_SHARED_LIBS=OFF \
  -DSDL2IMAGE_INSTALL=ON -DSDL2IMAGE_SAMPLES=OFF -DSDL2IMAGE_TESTS=OFF \
  -DSDL2IMAGE_VENDORED=ON -DSDL2IMAGE_BACKEND_STB=ON \
  -DSDL2IMAGE_AVIF=OFF -DSDL2IMAGE_JXL=OFF -DSDL2IMAGE_TIF=OFF \
  -DSDL2IMAGE_WEBP=OFF
cmake --build build/deps/android-sdl2-image --parallel 2
cmake --install build/deps/android-sdl2-image
```

The Engine's SDL2_image adapter then builds. An independent installed C-only
consumer linked `Proteus::proteus-sdl2-image` into an AArch64 Android ELF.
The cross package resolver fell back to the target's raw static archive
(reported by CMake); the consumer link passed with the stb backend and
vendored package mode. Actual PNG/JPEG decode output on Android remains
unverified.

## Build SDL2_mixer with WAV and MP3 support

Use SDL2_mixer 2.8.0 at commit
`a37e09f85d321a13dfcf0d4432827ee09beeb623`, with SDL2 already installed in
the overlay. This profile enables streaming WAV and the bundled minimp3
decoder, with unrelated codec dependencies disabled. Set `SDL2_MIXER_SOURCE`
to the reviewed checkout:

```sh
cmake -S "$SDL2_MIXER_SOURCE" -B build/deps/android-sdl2-mixer -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=android \
  -DPROTEUS_WORKSPACE="$workspace" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$overlay" \
  -DCMAKE_PREFIX_PATH="$overlay" -DBUILD_SHARED_LIBS=OFF \
  -DSDL2MIXER_INSTALL=ON -DSDL2MIXER_SAMPLES=OFF \
  -DSDL2MIXER_VENDORED=ON -DSDL2MIXER_CMD=OFF \
  -DSDL2MIXER_FLAC=OFF -DSDL2MIXER_GME=OFF -DSDL2MIXER_MOD=OFF \
  -DSDL2MIXER_MP3=ON -DSDL2MIXER_MP3_MINIMP3=ON \
  -DSDL2MIXER_MP3_MPG123=OFF -DSDL2MIXER_MIDI=OFF \
  -DSDL2MIXER_OPUS=OFF -DSDL2MIXER_VORBIS=OFF \
  -DSDL2MIXER_WAVE=ON -DSDL2MIXER_WAVPACK=OFF
cmake --build build/deps/android-sdl2-mixer --parallel 2
cmake --install build/deps/android-sdl2-mixer
install -D -m 644 "$SDL2_MIXER_SOURCE/src/codecs/minimp3/LICENSE" \
  "$overlay/share/licenses/SDL2_mixer/minimp3-CC0-LICENSE"
```

The independent Engine mixer consumer linked as an AArch64 Android ELF and
the archive exports the minimp3 decoder interface. The upstream installed
config includes `PkgConfigHelper` by bare name in vendored mode; Proteus's
SDL companion resolver now temporarily adds the selected config directory to
`CMAKE_MODULE_PATH` while loading it. The CC0 notice is separate from SDL2
mixer's Zlib license and must ship with the library. WAV/MP3 playback on an
Android device remains unverified.

## Build SDL2_ttf with bundled FreeType

Use SDL2_ttf 2.24.0 at commit
`2a891473eaf05ba1707a4b7913e6c4db7de7458a`, with SDL2 installed in the
overlay. Its bundled FreeType source is pinned by the SDL2_ttf checkout to
`12c5e620858bd503731091e9371d06c0a3e7c967`. This profile disables HarfBuzz
and builds static libraries:

```sh
cmake -S "$SDL2_TTF_SOURCE" -B build/deps/android-sdl2-ttf -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=android \
  -DPROTEUS_WORKSPACE="$workspace" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$overlay" \
  -DCMAKE_PREFIX_PATH="$overlay" -DBUILD_SHARED_LIBS=OFF \
  -DSDL2TTF_INSTALL=ON -DSDL2TTF_SAMPLES=OFF \
  -DSDL2TTF_VENDORED=ON -DSDL2TTF_HARFBUZZ=OFF
cmake --build build/deps/android-sdl2-ttf --parallel 2
cmake --install build/deps/android-sdl2-ttf
install -D -m 644 \
  "$SDL2_TTF_SOURCE/external/freetype/docs/FTL.TXT" \
  "$overlay/share/licenses/SDL2_ttf/FreeType-FTL-LICENSE"
```

The Engine's `proteus-sdl2-ttf` adapter and an independent installed C-only
consumer linked as AArch64 Android ELFs. FreeType's FTL notice is kept
alongside the SDL2_ttf Zlib license. Text rendering on an Android device
remains unverified.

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
Engine SDL2 bridge, threading, filesystem, graphics facade, UI, JsonCpp scene
loader, SDL2_image adapter, SDL2_mixer adapter, and SDL2_ttf adapter. Installed
C-only threading, image, mixer, and TTF consumers linked as AArch64 Android
ELFs. None was run. SDL2_net, APK packaging, SDL's Java Android project
integration, device execution, glyph output, and NDK sensor behavior remain
unverified in this workflow.

## Prepare the shared-SDL2 APK profile

The Android APK template uses SDL2's Java `SDLActivity`, which loads the SDL2
shared library separately from the app's `libmain.so`. Use a distinct binary
directory and overlay from the static-SDL2 profile above. With the pinned SDL2,
SDL2_image, SDL2_mixer, SDL2_ttf, and JsonCpp source directories set as
`SDL2_SOURCE`, `SDL2_IMAGE_SOURCE`, `SDL2_MIXER_SOURCE`, `SDL2_TTF_SOURCE`, and
`JSONCPP_SOURCE`, run from the repository root:

```sh
workspace="$PWD/build/proteus-workspace-android-apk"
overlay="$workspace/platforms/android"

cmake -S "$SDL2_SOURCE" -B build/deps/android-apk-sdl2 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=android -DPROTEUS_WORKSPACE="$workspace" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$overlay" \
  -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF
cmake --build build/deps/android-apk-sdl2 --parallel 2
cmake --install build/deps/android-apk-sdl2
```

Then build SDL2_image, SDL2_mixer, and SDL2_ttf using the sections above with
the same `workspace` and `overlay`. Their static archives can link into the app
while sharing the one SDL2 runtime. Enable the TTF adapter because the sample
UI references the text rendering path. Build and install the Engine into this
same overlay:

```sh
cmake -S engine -B build/engine/android-apk -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=android -DPROTEUS_WORKSPACE="$workspace" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$overlay" \
  -DCMAKE_PREFIX_PATH="$overlay" -DBUILD_SHARED_LIBS=OFF \
  -DPROTEUS_JSONCPP_SOURCE_DIR="$JSONCPP_SOURCE" \
  -DPROTEUS_ENGINE_BUILD_TESTS=OFF \
  -DPROTEUS_ENGINE_BUILD_EXAMPLES=OFF \
  -DPROTEUS_ENGINE_ENABLE_GLTF=OFF \
  -DPROTEUS_ENGINE_ENABLE_OPENGL=OFF
cmake --build build/engine/android-apk --parallel 2
cmake --install build/engine/android-apk
```

The native half of the APK template can be checked before invoking Gradle:

```sh
cmake -S templates/proteus-game-testbed -B build/android-apk/libmain -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=android -DPROTEUS_WORKSPACE="$workspace" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$overlay"
cmake --build build/android-apk/libmain --target proteus_app --parallel 2
file build/android-apk/libmain/libmain.so
readelf -d build/android-apk/libmain/libmain.so | rg NEEDED
```

With NDK r30 / Clang 21, the native target linked as AArch64 and declared
`libSDL2.so` as a runtime dependency; image, mixer, and TTF archives link into
`libmain.so`. This validates the native CMake/link half only. Gradle/APK
packaging still requires API 35, Gradle, and SDL2's Android Java project, none
of which is available in the current local installation.
