# Proteus SDL2 window template

Small standalone SDL2 application for checking an SDL2 portlib and its platform
window path. It prefers `SDL_Renderer`, then falls back to the window surface.
Press Escape or close the window to exit.

## Configure with Proteus

Pass the Proteus toolchain and target platform explicitly. Use a fresh build
directory for each target SDK/ABI:

```sh
cmake -S templates/sdl2-window -B build/sdl2-wiiu \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=wiiu \
  -DPROTEUS_WORKSPACE=/path/to/proteus-workspace \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/sdl2-wiiu --parallel 2
```

When configuring without the Proteus toolchain, pass the directory containing
Proteus's `FindSDL2.cmake`:

```sh
cmake -S templates/sdl2-window -B build/sdl2-local \
  -DPROTEUS_TOOLCHAIN_MODULES="$PWD/proteus-toolchain/modules"
cmake --build build/sdl2-local --parallel 2
```

An SDK can provide `SDL2Config.cmake`, pkg-config metadata, or headers and
libraries in its portlib root. For a custom location, set
`-DPROTEUS_PORTLIB_ROOT=/absolute/path/to/target/portlib`. The resolver expects
the selected portlib to match the target ABI; this template does not build or
validate the SDK itself.

## Portlib checks

The engine's `proteus_sdl2_portlib_test` executable checks SDL2 version,
timer/event queue, video initialization, window creation, and software renderer
clear/present. Window and renderer checks are reported as skipped when the
port does not expose those features. Add `--require-window` or
`--require-renderer` to make them mandatory for a particular target profile.
The audio subsystem is also checked and can be required with `--require-audio`.

Build it while configuring Proteus Engine with
`-DPROTEUS_ENGINE_BUILD_SDL2_TESTS=ON`. Cross builds compile and link the test;
they must not run the target executable on the host. Native builds also
register it with CTest, using SDL's dummy video/audio drivers where supported.

The checks confirm only the paths they actually run. A successful cross link
does not prove packaging, emulator behavior, audio output, controller input,
or hardware operation.
