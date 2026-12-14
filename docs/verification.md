# Foundation verification
## Original foundation checkpoint (historical)

The following was the initial M0/M1 verification snapshot. Later dated entries
and milestone evidence below supersede its GUI/CLI and toolchain status.

Linux GCC 14.2, CMake 3.31.6, Ninja 1.12.1: native configure, build, core CTest, install and independent find_package consumer passed. Mock Wii U SDK selected via DEVKITPRO and configured/built using host compiler; this is not console compilation. No real console SDK or hardware tested. Host GUI/CLI, community portlibs, rendering and audio were not implemented at this checkpoint. Automatic SDK identity did not fingerprint compiler binaries; specify a versioned PROTEUS_TOOLCHAIN_ID. Candidate SDK filenames were unverified hints. Cross pkg-config and dependency isolation needed further tests.

## ProteusSDK Editor bootstrap preview

Linux build and focused verification for the initial Editor project workflow:

- Configured the Workbench with CLI, GUI, and tests enabled using Ninja; built
  `proteus`, `proteus-gui`, and `project_manifest_test` successfully.
- `project_manifest_test` passed. It exercises empty-directory initialization,
  manifest metadata round-trip, CMake starter linkage, non-empty-directory
  rejection, and project-relative path traversal rejection.
- In an empty temporary directory, `proteus --init` created a titled starter
  project. `engine-project-build linux` configured, built, and installed the
  generated Proteus Engine consumer successfully.
- The GUI target compiled, but the Editor setup and loaded-project workflows
  have not been interactively exercised. The generated scene remains data only;
  Wii U and PS3 builds of this new starter have not been verified.

## Editor workspace and PS3/Xbox compiler follow-up (2026-12-13)

- The primary Editor view now uses a separate workspace with Project Files,
  Scene Tree, Viewport, Node Inspector, and Output panels. The secondary Managers
  workspace has separate SDK Manager and Portlibs tabs. Portlib recipe builds
  remain unavailable because the staged recipe build service is not implemented.
- The Editor target picker is intentionally limited to Linux, Wii, Wii U, and
  PS3, the targets with recorded compile/link probes. The menu has Build Engine,
  Build Project, and Build Engine + Project; an inline Build Engine button is
  shown when the selected target's Engine package is absent.
- Dear ImGui's public docking API is confirmed in the fetched `v1.91.9b-docking`
  source. The GUI rebuild did not complete in this environment, so the layout
  and docking interaction still require a successful build and manual check.
- The focused PS3 C++ compiler override fixture passed. A real PS3 `sdk-verify`
  using PS3Dev PPU GCC 7.2.0 compiled and linked the C/C++ probe and identified
  the target architecture. This verifies the local SDK/toolchain probe, not
  packaging or hardware.
- NXDK discovery now recognizes the SDK's `nxdk-cc` and `nxdk-cxx` wrappers and
  its vendor toolchain's `NXDK_DIR` requirement. The synthetic toolchain fixture
  passed. A real probe with only `NXDK` set correctly compiled its C test source
  to an object. The link step failed because `lld` is absent from the host PATH
  (`nxdk-link: lld: not found`), before the probe reached C++ compilation.
  Xbox is therefore excluded from the Editor's known-working target list. No
  Xbox executable link or hardware support is claimed.

## Sample package, project starter, and embedded icon (2026-12-13)

- Added an original Proteus mascot PNG, editable SVG wordmark, short original
  PCM WAV melody, DejaVu Sans font with its upstream license, JSON fixture, and
  glTF 2.0 triangle with embedded buffer data. The GUI pixel icon is compiled
  into its C++ source and the `proteus-gui` target builds successfully.
- `project_manifest_test` passed with checks for the copied assets, SDL2 engine
  targets, and generated window/renderer source. An actual `proteus --init`
  project configured and built against the installed Linux Engine package, then
  its executable created and closed an SDL2 dummy-driver window with `--frames`.
  The same generated project compiled and linked for Wii, Wii U, and PS3.
- `proteus_game_testbed --sample --frames 20` passed on Linux with SDL dummy
  video/audio drivers. It loaded and rendered the 1254x1254 PNG, rasterized
  platform/Engine text from the bundled font, played the WAV, parsed the JSON
  and glTF fixtures, and used SDL's software renderer.
- The asset-bundled testbed configured, compiled, linked, and copied assets for
  Wii (32-bit big-endian PowerPC ELF), Wii U (32-bit big-endian PowerPC ELF),
  and PS3 (64-bit big-endian PowerPC ELF). No target binary was executed.
- The generated starter also linked for Wii and Wii U as 32-bit big-endian
  PowerPC ELFs and for PS3 as a 64-bit big-endian PowerPC ELF. This check caught
  and fixed missing `SDL2main` startup linkage on Wii/Wii U and direct use of
  PS3's advertised-but-missing shared SDL2 library instead of the static target
  selected by Proteus. The executables were not run on target.
- The Wii SDL2_ttf package metadata omitted Brotli used by its shared PPC
  FreeType archive; the Proteus find module now adds the dependency from the
  corresponding devkitPro PPC portlib root. PS3's FreeType similarly needed
  zlib, also added from the selected PS3 portlib root. The PS3 profile lacks
  SDL2_mixer, so its sample compiles the direct SDL2 queued-WAV path instead.
- Target image/font/audio behavior, controller input, and visual quality still
  need emulator or hardware runs. The sample scene JSON is descriptive; a Node
  scene loader and general scene-to-executable exporter are not implemented.

## Project Export and console package artifacts (2026-12-13)

- Added Project → Export Project with separate homebrew/launcher and installable
  package choices. The GUI and CLI use the same export service. The generated
  starter includes WUT's `wut_create_rpx(proteus_app)` helper for Wii U builds.
- `export-homebrew wii` built the generated starter, converted its ELF with
  devkitPro `elf2dol`, and staged `boot.dol`, `meta.xml`, a 128x48 icon, assets,
  and scenes under `exports/<project>/wii/apps/<project>`.
- `export-homebrew wiiu` built the starter as ELF and RPX, staged its Homebrew
  Launcher folder with a 128x128 icon, and used devkitPro `wuhbtool` to produce
  a WUHB containing the RPX, icon, and project assets.
- `export-homebrew ps3` built a standalone SELF and icon. `export-ps3-pkg` used
  PSL1GHT `make_self_npdrm`, `sfo.py`, `pkg.py`, and `package_finalize` to
  produce a 3.0 MiB homebrew PKG. The SDK packager expects its input directory
  argument to end in `/`; Proteus supplies that form.
- Host GUI and CLI targets compile successfully. The GUI was not opened
  interactively. DOL, WUHB, SELF, and PKG artifacts were generated, but none
  was installed or executed on a console or emulator. Wii WAD and Wii U WUP
  generation remain unavailable; artifact creation is not device validation.

## 0.0.2
Native CLI compiled; external static C library configured, built and installed into a temporary workspace. Local Git clone and fast-forward update (already up to date) succeeded. GUI dependencies unavailable due to DNS/network restrictions; GUI not compiled. No console hardware or SDK tests.

## 0.0.3 verification
Native host CLI and core compiled; CTest core passed. A fixture CMake project configured, built and installed through CLI; registry listed one file and detected its removal. SDL2 headers are absent in this environment, so the SDL2 backend was not compiled. GUI, console builds, and static SDK dependency closure remain unverified. Registry records installs but does not prevent collisions or roll back partial installs.

## 0.0.4
Host CLI compiled and presets validated. GUI configure blocked by missing SDL2 development headers/library; neither renderer compiled or executed. Official ImGui backends replace rlImGui.


## v0.0.4a — SDK discovery and project import

- Shared host discovery checks DEVKITPRO, DEVKITPPC, PS3DEV, PSL1GHT, NXDK, PSPDEV, VITASDK, OO_PS4_TOOLCHAIN and Android NDK variables. Explicit paths take precedence; candidate files must exist. Xbox uses the original Xbox nxdk wrapper, not Xbox 360.
- `proteus discover wiiu` reports detected paths; GUI Detect SDK rescans. Saved paths remain overrides.
- Project selection validates the root CMakeLists.txt (or an explicitly supplied CMakeLists.txt path), expands ~/ and keeps configuration/options separate. No recursive guessing of nested projects.
- Configure uses the installed Proteus.cmake, out-of-source build directory and target prefix. Both stdout and stderr are captured; GUI reports exit status.
- Verified native CLI build, synthetic SDK path discovery for Wii U/PS3/Xbox, native external configure/build, missing CMakeLists rejection and intentional configure failure output. GUI and real console SDKs remain unverified. Candidate toolchain locations are hints, not proof of SDK compatibility.

## SDL2 console portlib link probes (2026-12-06)

A real linked consumer probe was prepared to resolve SDL2 and SDL2_image on Wii, Wii U, and PS3, with SDL2_mixer added where the installed port provides it. Proteus.cmake selected the installed Wii and Wii U devkitPro toolchains and the installed PS3 toolchain. All three compiler probes stopped before C compilation because the toolchain executables require newer host glibc versions: devkitPPC requires GLIBC_2.36 and the PS3 compiler requires GLIBC_2.38. No SDL2 library link result is claimed. Portlib files are present under `/opt/devkitpro/portlibs/{wii,wiiu}` and `/home/topher/bin/ps3dev/portlibs/ppu`. Proteus.cmake now adds these platform-specific portlib prefixes to target package search. Retest on a compatible host before claiming compile or link support.

## Source-checkout toolchain entry point (2026-12-11)

The `find_sdl2_target_prefix` fixture configured through `cmake/toolchains/Proteus.cmake` and linked an SDL2 bridge consumer with GCC 13.3.0. The fixture used a synthetic Wii U SDK and host compilers. It verifies dispatcher and package lookup behavior with the synthetic SDK.

The independent native Engine configure, build, and CTest run also passed all six tests (`cmake -S engine -B build/resume-engine -G Ninja`, `cmake --build build/resume-engine --parallel 2`, and `ctest --test-dir build/resume-engine --output-on-failure`).

The native manager build passed all eight CTest checks (`cmake --preset host-cli -B build/resume-cli`, `cmake --build build/resume-cli --parallel 2`, and `ctest --test-dir build/resume-cli --output-on-failure`).

## Publication audit (2026-12-11)

Host environment: Linux x86-64, glibc 2.39, GCC 13.3.0, CMake 3.28.3, and Ninja 1.11.1.

- The native manager passed eight CTest checks, and the standalone Engine passed six. The Engine package installed into a staging prefix, an independent consumer linked and ran, and the game testbed ran three frames with SDL's dummy drivers. A package built with no SDL2 in a synthetic SDK also linked into an independent consumer.
- SDLRenderer2 and OpenGL3 Workbench binaries built and remained running through five-second startup checks with `SDL_VIDEODRIVER=offscreen`. Interactive GUI actions remain unverified.
- The standalone installer staged a toolchain into a path containing spaces. An independent C project configured and built through that installed toolchain. The CLI also configured, built, installed and listed the external library in a fresh workspace. A recursive vendor toolchain was rejected with an explicit error.
- The optional FFmpeg configuration failed with a missing-component diagnostic on a host with stale cached paths and without the required `avformat` and `avcodec` development files. FFmpeg playback remains unverified in this audit.
- Real Wii and Wii U builds used devkitPPC GCC 16.2.0. The Wii SDL2 2.28.5 window template linked as a PowerPC ELF. The Wii U Engine built with SDL2 2.32.10, its SDL2 probe linked, and the independent game testbed linked against the installed Engine package and the SDK's static SDL companion libraries. PS3Dev PPU GCC 7.2.0 linked the SDL2 2.0.22 window template, Engine SDL2 probe, and game testbed as 64-bit big-endian PowerPC ELFs. The PS3 testbed linked the Engine's SDL2_image and SDL2_ttf support. These checks ended at link and artifact inspection.
- Workbench `sdk-verify` configured and linked C/C++ probes for Linux, Wii, Wii U, and PS3. The PS3 check passed with an explicit path and with automatic discovery of the installed vendor file. The probe reads CMake's actual artifact path, including the `.elf` suffix used by devkitPPC.
- Native application and test builds used the existing fetched dependency prefix. A separate empty-cache run fetched SDL2 and built and installed both JSON dependencies. The full clean dependency bundle was still building at the end of the local audit. The GitHub workflow exercises the complete first-run build on a clean runner.

To reproduce the Wii U Engine and testbed link checks with devkitPro configured, run from the repository root.

```sh
toolchain="$PWD/cmake/toolchains/Proteus.cmake"
workspace="$PWD/build/verify-wiiu-workspace"
cmake -S engine -B build/verify-wiiu-engine -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DPROTEUS_PLATFORM=wiiu \
  -DPROTEUS_WORKSPACE="$workspace" -DCMAKE_BUILD_TYPE=Release \
  -DPROTEUS_ENGINE_BUILD_SDL2_TESTS=ON -DPROTEUS_ENGINE_BUILD_EXAMPLES=OFF
cmake --build build/verify-wiiu-engine --parallel 2
cmake --install build/verify-wiiu-engine --prefix "$workspace/platforms/wiiu"
cmake -S templates/proteus-game-testbed -B build/verify-wiiu-game -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$toolchain" -DPROTEUS_PLATFORM=wiiu \
  -DPROTEUS_WORKSPACE="$workspace" -DCMAKE_BUILD_TYPE=Release
cmake --build build/verify-wiiu-game --parallel 2
file build/verify-wiiu-engine/proteus_sdl2_portlib_test.elf \
  build/verify-wiiu-game/proteus_game_testbed.elf
```

## Console rendering probes (2026-12-11)

The separate [rendering probe project](../tests/console-render) links the
installed Engine SDL2 bridge and its SDL2 software-renderer helper. Its
executables linked for Wii, Wii U, and PS3 with the SDKs and SDL2 versions above.
The expected artifacts were 32-bit big-endian PowerPC ELFs on Wii and Wii U,
and a 64-bit big-endian PowerPC ELF on PS3.

Upstream raylib 5.5 with `PLATFORM=SDL` failed with audio enabled on all three
SDKs. Its miniaudio code requires `dlfcn.h` and pthread interfaces unavailable
in these SDK builds. The audio-disabled Release build linked a window and
rectangle probe on all three targets. The SDL desktop renderer still requests
an OpenGL context, which requires target validation.

Dear ImGui v1.91.9b compiled with its official SDL2 platform and SDLRenderer2
backends on all three targets. The initial executable links failed because
ImGui's default desktop launcher referenced `execvp` and `waitpid`. The probe
linked on all three targets after enabling ImGui's
`IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS` option for cross builds. These probes
verify compilation, linking, and artifact architecture. Console rendering,
controller input, packaging, and hardware execution remain unverified.

## Engine rendering layers (2026-12-12)

Built and staged the optional ImGui SDL2 Engine target for Wii, Wii U, and PS3.
The independent `engine-imgui` consumer linked a PowerPC executable on each
target and included the new SDL2 software clear and rectangle APIs. The
independent `native-clear` consumer also linked the installed GX2 adapter on
Wii U and the installed RSX adapter on PS3. The latter probe references the
native calls without allocating or presenting a GPU surface.
The console ImGui builds used a Release profile with C++ optimization disabled
for the probe. On Linux, all six Engine CTest checks passed and the installed
`engine-imgui` consumer ran using SDL's dummy video and audio drivers.

The standalone raylib port configured with the PS3 toolchain and built and
installed a Release archive on Wii U. The installed Wii U archive linked into
the independent raylib window and rectangle probe. After reconfiguring and
reinstalling Engine, the same probe linked `proteus_raylib_version` from the
exported Engine raylib target. The installed archive uses Proteus-prefixed QOI
symbols and the pkg-config metadata names SDL2 as the private dependency. The
console checks were compile and link checks.

## SDK Workbench and C++ testbed follow-up (2026-12-12)

The Workbench now reads SDK setup names and links from `recipes/sdk_manifest.json`.
Synthetic SDK discovery fixtures verified Android NDK toolchain lookup, PS3
`PS3DEV` priority over `PSL1GHT`, separate `ppu-gcc` and `ppu-g++` detection,
and nxdk C/C++ compiler reporting. The PS3 toolchain wrapper also switches a
vendor C++ compiler that incorrectly aliases the C driver to the matching PPU
C++ compiler. A synthetic CMake toolchain fixture also verified that the PS3
wrapper corrects a vendor file that points C++ at `ppu-gcc`. The GUI build
succeeded; five selected manager CTest checks passed. Android was only checked with a synthetic NDK directory; no Android
compile or link is claimed.

The GUI now separates SDK Manager mode from Project Manager mode, provides
manifest install/update guidance, highlights discovered SDK toolchains, sorts
visible file picker entries alphabetically, hides dot entries, and uses a red
ImGui palette. This is a build check only; interactive GUI behavior was not
exercised in this session.

## PS3 SDK-root compiler path repair (2026-12-12)

The PS3 wrapper now seeds `PS3DEV` from `PROTEUS_SDK_ROOT` before including a
vendor toolchain. This fixes nested vendor files that derive an incomplete SDK
root from their own directory. It also corrects a missing C or C++ compiler
path using candidates under the selected root. A focused fixture clears
inherited `PS3DEV`, uses a nested vendor toolchain, and checks both compilers
under the fixture SDK root. It passed with
`cmake -DTEST_ROOT=/tmp/proteus-ps3-compiler-regression-2 -DPROTEUS_TOOLCHAIN=<checkout>/cmake/toolchains/Proteus.cmake -P tests/ps3_cxx_compiler_test.cmake`.

No SDK installer or upstream SDK build script was executed. The SDK Manager
supports devkitPro package groups through dkp-pacman, checksum-verified SDK
archives through explicit URL/SHA256 input, and the LibXenon source recipe when
a full commit is supplied. PS3Dev's source build spans separately pinned
repositories and remains documented/manual; the Manager can install a selected
PS3Dev release archive. The GUI compile check did not finish after CMake
regenerated its build tree, so the new revision/archive input widgets are not
reported as compiled here.

The Engine's SDL2 renderer, mixer, raylib SDL bridge, GX2 clear adapter, RSX
clear adapter, and the game testbed were moved to C++ translation units while
retaining C ABI headers. The Engine built for Wii, Wii U, and PS3. The C++ game
testbed, including JSON and glTF parsers, linked for Wii, Wii U, and PS3. The
PS3 testbed compiles reviewed jsoncpp source with a local compatibility header
for its older libstdc++ `std::snprintf` declaration; upstream source was not
modified. PS3 SDL2_mixer and raylib were unavailable in the selected SDK
prefixes, so those optional checks were omitted.

On Linux, the game testbed selected SDL's software renderer under dummy video
and audio drivers, loaded a PNG, WAV, MP3, JSON, and glTF fixture, and returned
failure for malformed JSON and glTF fixtures. The manager's SDK discovery,
repository, sysroot, and JSON CTests passed. Wii, Wii U, and PS3 results stop at
compile/link; audio output, controller input, GPU presentation, packaging,
emulator, and hardware behavior remain unverified.

Opt-in `godot-cpp` binding compile smoke tests are available for Wii, Wii U,
GameCube, PS3, and Xbox 360 LibXenon when the relevant SDK environment and
compiler are present at configure time. They require a user-provided source
checkout and full reviewed commit hash, copy it into the build tree, and compile
the binding archive with the target compiler. The checks are disabled by
default and were not run because no reviewed `godot-cpp` checkout/revision was
provided. They do not test a Godot engine port, platform runtime, rendering,
export templates, or console packages. Those remain downstream work in
`PLANS.md`.

## SDK Manager tabs and environment aliases (2026-12-12)

SDK Manager controls are now grouped into Select SDK, SDK Install / Updates,
and a DevkitPro tab shown for DevkitPro platform profiles. The lower output pane
uses about half of the Workbench content height. SDK discovery now checks
Android `ANDROID_NDK_ROOT` and `NDK_ROOT`/`NDK_HOME` aliases as well as the
existing NDK names, and original Xbox supports `NXDK_ROOT`. The focused
`sdk_discovery_test` fixture passed for `ANDROID_NDK_ROOT` and `NXDK_ROOT`.
The GUI target rebuilt successfully, and `main.cpp` passed a syntax-only C++
compile. No Android or Xbox SDK build was attempted; these tests verify path
discovery only.

## Native GX, GX2, and RSX clear adapters (2026-12-13)

The native clear adapter now has a libogc GX path for Wii and GameCube. It
accepts a caller-initialized external framebuffer (XFB), sets the GX copy-clear
color, and records `GX_CopyDisp` to copy the current EFB into that XFB. Wii U
continues to use `GX2ClearColor` on a caller-owned GX2 color buffer. PS3 uses
`rsxSetClearColor` and `rsxClearSurface` on a caller-bound A8R8G8B8 surface.
The public header keeps SDK types out of the C ABI and documents the borrowed
target and caller-owned display lifecycle.

With devkitPro devkitPPC GCC 16.2.0, the Engine configured and built with
`PROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON` for GameCube, Wii, and Wii U. An
independent `native-clear` consumer linked for all three and produced
32-bit big-endian PowerPC ELF executables. With PS3Dev PPU GCC 7.2.0, the
Engine built with RSX enabled and the independent consumer linked as a
64-bit big-endian PowerPC ELF. The consumer calls the adapter with a null
target to exercise the error path. It also calls the capability query and
checks the expected backend and color-clear bit if run. Only compile/link was
performed here, so those values do not have target-runtime evidence. Reproduce
the four SDK compile/link checks with:

```sh
set -e
for platform in gamecube wii wiiu ps3; do
  workspace="$PWD/build/gfx-workspace-$platform"
  cmake -S engine -B "build/gfx-engine-$platform" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
    -DPROTEUS_PLATFORM="$platform" -DPROTEUS_WORKSPACE="$workspace" \
    -DPROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON \
    -DPROTEUS_ENGINE_BUILD_TESTS=OFF -DPROTEUS_ENGINE_BUILD_EXAMPLES=OFF \
    -DCMAKE_BUILD_TYPE=Release
  cmake --build "build/gfx-engine-$platform" --parallel 2
  cmake --install "build/gfx-engine-$platform" --prefix "$workspace/platforms/$platform"
  cmake -S tests/console-render -B "build/gfx-probe-$platform" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
    -DPROTEUS_PLATFORM="$platform" -DPROTEUS_WORKSPACE="$workspace" \
    -DPROBE=native-clear -DCMAKE_BUILD_TYPE=Release
  cmake --build "build/gfx-probe-$platform" --parallel 2
done
```

The GameCube, Wii, and Wii U SDK SDL2_image package files emit a developer warning because
they request a shared library on a static-only target; CMake selected the
available static package and the Engine/consumer links completed. PS3's vendor
toolchain also emits a CMake minimum-version deprecation warning. These are
SDK/package warnings, not rendering validation. No target executable was run;
clear output, scanout, synchronization, packaging, emulator behavior, and
hardware output remain unverified. Depth, blending, native GPU geometry, and
presentation on GX/GX2/RSX are still open M6 work.

## SDL2 indexed 2D and projected 3D geometry (2026-12-14)

The Engine exports `Proteus::proteus-gfx-sdl2` and a C ABI for colored or
textured indexed 2D triangles plus MVP-transformed 3D triangles. The 3D path
sorts by average clip-space depth and submits through SDL_RenderGeometry; it
does not provide a depth buffer, geometric clipping, or perspective-correct
interpolation. On Linux, `gfx_sdl2_geometry` draws into SDL's software renderer
and checks colored 2D pixels, a textured triangle, projected 3D pixels,
back-to-front ordering, and invalid indices. It passed. The full Engine CTest
run in this build tree passed 7/7 after all geometry, texture, ordering, and
validation cases were added.

The Engine library and independent geometry consumer compiled and linked for
GameCube, Wii, Wii U, and PS3 using the SDKs and SDL2 ports recorded above.
Artifacts were 32-bit big-endian PowerPC ELFs for Nintendo targets and a
64-bit big-endian PowerPC ELF for PS3. Those cross builds verify SDL_RenderGeometry
headers and link integration only. No console binary was executed, so
accelerated renderer support and visible output are not established. Reproduce
the console compile/link check with:

```sh
set -e
for platform in gamecube wii wiiu ps3; do
  workspace="$PWD/build/gfx-geometry-workspace-$platform"
  cmake -S engine -B "build/gfx-geometry-engine-$platform" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
    -DPROTEUS_PLATFORM="$platform" -DPROTEUS_WORKSPACE="$workspace" \
    -DPROTEUS_ENGINE_BUILD_NATIVE_CLEAR=OFF \
    -DPROTEUS_ENGINE_BUILD_TESTS=OFF -DPROTEUS_ENGINE_BUILD_EXAMPLES=OFF \
    -DCMAKE_BUILD_TYPE=Release
  cmake --build "build/gfx-geometry-engine-$platform" --parallel 2
  cmake --install "build/gfx-geometry-engine-$platform" --prefix "$workspace/platforms/$platform"
  cmake -S tests/console-render -B "build/gfx-geometry-probe-$platform" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
    -DPROTEUS_PLATFORM="$platform" -DPROTEUS_WORKSPACE="$workspace" \
    -DPROBE=geometry -DCMAKE_BUILD_TYPE=Release
  cmake --build "build/gfx-geometry-probe-$platform" --parallel 2
done
```

## Engine tab, SDK verification status, and Debug output (2026-12-12)

The Workbench now uses one SDK Manager tab bar with Select SDK, SDK Install /
Updates, conditional DevkitPro, and Engine. Tab selection from menus is applied
once so the programmatic selection flag does not override a user's tab click on
every frame. The Engine tab owns project path, configuration, Android ABI,
CMake options, jobs, and build actions; it defaults to
`templates/proteus-game-testbed`. SDK status distinguishes configured paths
from a passing SDK compile/link/architecture probe. The Debug menu can show
diagnostics and a separate debug log. The sample now directly links the Engine
core and prints its runtime version.

`engine-sample-build` installs Proteus Engine, then configures, builds, and
installs the sample for the selected profile. The GUI target was rebuilt after
these changes. The combined workflow passed on Linux, Wii U, Wii, and PS3 using
isolated `/tmp/proteus-engine-*-smoke` workspaces. Each run compiled and
installed Engine and then compiled, linked, and installed
`proteus_game_testbed`. The Wii U and Wii builds used devkitPPC 16.2.0 from
`/opt/devkitpro`; PS3 used GCC 7.2.0 from `/home/topher/bin/ps3dev`. Separate
`sdk-verify` C/C++ compile, link, and target-architecture probes passed for
Wii U, Wii, and PS3. No target binaries were run, packaged, or hardware-tested.

The Wii and Wii U SDK `SDL2_image` package configs warn that they request a
shared library on a static-only target; CMake selected static and the builds
completed. PS3's vendor toolchain warns about its old CMake minimum version;
PS3 SDL2_mixer, SDL2_net, and raylib were unavailable, but the sample linked
with those optional features disabled. Generic recipe-based portlib rebuilding
is still unimplemented; the Engine tab currently lists installed portlibs and
available recipes, while DevkitPro package operations remain separate.

The full Workbench CTest run passed 10 of 11 tests; the PS3 C++ compiler fixture
failed because it reused a build tree with a stale toolchain fingerprint. The
fixture now removes only its generated test root before setup, and its focused
CTest rerun passed (1/1). The full suite was not rerun after this fixture fix.

On feature branch `codex/m1-toolchain-build-audit`, the new
`toolchain_paths_and_idempotence` CTest passed. It configures and builds a fake
Wii U consumer with SDK, vendor toolchain, workspace, project, and build paths
containing spaces; includes the dispatcher twice; and checks the missing SDK
diagnostic. It also proves target `find_library` and `find_package` results
come from the SDK portlib prefix while host-only sentinel artifacts are not
selected. The new `external_cmake_pipeline` CTest also passed: it configures,
builds, and installs a local CMake library without Engine linkage or network
fetching, then checks that an intentional compile error returns a failure and
compiler output through the shared process runner.
