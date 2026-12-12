# Optional godot-cpp binding compile checks

These opt-in CTest probes assess whether a target SDK compiler can compile the
`godot-cpp` GDExtension bindings into a static archive. They do not build the
Godot engine, implement a console Godot platform, or validate export templates,
runtime APIs, rendering, packaging, emulation, or hardware.

Upstream `godot-cpp` uses SCons. The probe uses its Linux compile profile to
generate and compile the generic binding code with the selected console C++
compiler and target architecture. The resulting artifact is an ABI compile
smoke result only; Linux platform defines do not represent a console port.
Platform-specific Godot support requires a separate, reviewed integration.

Provide a local, clean Git checkout pinned to a full commit (the downstream
Godot 4.3 integration plan currently targets the matching `godot-cpp` 4.3
branch). CMake verifies `HEAD`, and the test copies the source without `.git`
metadata into the build tree before running SCons. No upstream source is fetched
or modified by this test setup.

```sh
cmake -S . -B build/godot-smoke \
  -DPROTEUS_BUILD_GUI=OFF \
  -DPROTEUS_ENABLE_GODOT_CPP_SMOKE_TESTS=ON \
  -DPROTEUS_GODOT_CPP_SOURCE=/path/to/godot-cpp \
  -DPROTEUS_GODOT_CPP_REVISION=<full-reviewed-commit>
cmake --build build/godot-smoke --parallel 2
ctest --test-dir build/godot-smoke -L opt-in --output-on-failure
```

Available probes are registered from SDK environment roots present during
CMake configure: `DEVKITPPC` registers Wii, Wii U, and GameCube; `PS3DEV`
registers PS3; `DEVKITXENON` registers Xbox 360 LibXenon. Missing compilers are
reported at configure time and produce no test entry. Use a fresh CMake build
directory after changing SDK paths or compiler versions.
