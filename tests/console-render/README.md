# Console rendering link probes

Use an installed Proteus Engine package and the same SDK, workspace, and build
profile for the probe. These checks build target artifacts; the Android
`engine-imgui` profile is an SDLActivity-compatible shared library. Inspect
the artifacts on the host and use the intended device to test rendering.

Run from the repository root with the appropriate SDK environment configured.
Replace `wiiu` with `wii` or `ps3`. Use separate binary directories for
each platform and probe.

```sh
platform=wiiu
workspace="$PWD/build/render-workspace"
toolchain="$PWD/cmake/toolchains/Proteus.cmake"

cmake -S engine -B "build/engine-$platform" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DPROTEUS_PLATFORM="$platform" \
  -DPROTEUS_WORKSPACE="$workspace" -DCMAKE_BUILD_TYPE=Release
cmake --build "build/engine-$platform" --parallel 2
cmake --install "build/engine-$platform" --prefix "$workspace/platforms/$platform"

cmake -S tests/console-render -B "build/bridge-$platform" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DPROTEUS_PLATFORM="$platform" \
  -DPROTEUS_WORKSPACE="$workspace" -DCMAKE_BUILD_TYPE=Release
cmake --build "build/bridge-$platform" --parallel 2
```

The default probe links Proteus's SDL2 lifecycle bridge and SDL2 window and
software-renderer helper. To add Dear ImGui, configure a separate probe build
with `-DPROBE=imgui -DIMGUI=/absolute/path/to/imgui`. Use the pinned ImGui
revision in `cmake/NativeDependencyPins.cmake`. This builds Dear ImGui and its
official SDL2 platform and SDLRenderer2 backends. The cross build disables
ImGui's desktop shell launcher. `-DPROBE=engine-imgui` links the installed
Engine wrapper; for Android this probe builds SDLActivity-compatible shared
`libmain.so` instead of a process executable.

For the versioned portable graphics C facade, configure an installed Engine
consumer with `-DPROBE=facade`. This verifies the exported facade target and
its C ABI link against the selected SDK's SDL2 fork. The probe does not run the
target ELF; SDL2 renderer output and actual console presentation need a device.

For the backend-independent action-map C ABI, configure an installed Engine
consumer with `-DPROBE=input`. This links `Proteus::proteus-input`, evaluates a
keyboard binding, and runs on the host or target. It does not exercise SDL
device discovery or controller hardware.

For upstream raylib, first configure its source as a separate target build
with the same toolchain, platform, workspace and Release profile. Use
`-DPLATFORM=SDL -DBUILD_EXAMPLES=OFF -DCUSTOMIZE_BUILD=ON -DSUPPORT_MODULE_RAUDIO=OFF`.
Configure another probe build with `-DPROBE=raylib`,
`-DRAYLIB_LIBRARY=/absolute/path/to/libraylib.a`, and
`-DRAYLIB_HEADERS=/absolute/path/to/raylib/src`. Build the `raylib_probe`
target. This exercises raylib's own SDL desktop platform layer and its
OpenGL-based draw path at link time. Hardware execution is needed to validate
graphics context creation and presentation.

Enable `-DPROTEUS_ENGINE_ENABLE_LUA=ON` when building the Engine. For an
installed package, configure a separate probe with `-DPROBE=lua` and link
`Proteus::proteus-lua`. For SDK compile/link checks before a full Engine install,
also pass `-DPROTEUS_LUA_INCLUDE_DIR=/path/to/lua/src` and
`-DPROTEUS_LUA_LIBRARY=/path/to/liblua.a`. This verifies target compilation
and link integration only; the target executable is never run on the host.

For the experimental PS3 native renderer, build/install the Engine with
`PROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON` and
`PROTEUS_ENGINE_BUILD_RSX_RENDERER=ON`. CMake finds PSL1GHT's host `cgcomp`
and `bin2s` from `PS3DEV`/`PSL1GHT`, or accepts explicit
`PROTEUS_RSX_CGCOMP` and `PROTEUS_RSX_BIN2S` paths. Then configure this project
with `-DPROBE=rsx`. The probe references the exported color and textured mesh,
texture, and state symbols and links a PS3 ELF; it does not create an RSX
context or perform GPU work.

For the experimental Wii U native renderer, build/install the Engine with
`PROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON` and
`PROTEUS_ENGINE_BUILD_GX2_RENDERER=ON`. Configure this project against the
installed prefix with `-DPROBE=gx2`; it links the exported color/textured
geometry and owned render-target APIs into a Wii U ELF. The probe does not load
shaders, allocate GX2 resources, or execute on hardware.
