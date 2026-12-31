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

## ScrollBox pointer and keyboard input (2026-12-22)

- Linux engine build compiled `proteus_scene_input_test` and `proteus-ui-sdl2`.
- CTest passed `scene_input_dispatch`, `wiiu_scene_input_routing`, and
  `scene_display_ui_routing` (3/3). The input fixture verifies wheel clamping,
  keyboard scrolling, scrollbar thumb drag, pointer release, and emitted scroll
  signals. These are host-side scene/UI tests; no console renderer or hardware
  drag behavior was exercised.
- The full engine suite passed 37/38 after rebuilding its stale core test
  executable. `network_tcp_framing` could not create its loopback socket in the
  restricted runner; this is an environment limitation, not a passing result.

## GX2 and RSX ScrollBox rendering (2026-12-22)

- Added native child offsetting and nested scissor intersection for ScrollBox,
  plus horizontal/vertical track and thumb draws using inherited Theme colors.
- `ninja -C build/engine/wiiu proteus-ui-gx2` compiled and linked with the local
  WUT/devkitPPC profile. `ninja -C build/engine/ps3 proteus-ui-rsx` is up to
  date after compiling and linking the changed RSX adapter. GameCube and Wii
  `proteus-ui-gx` and scene targets are up to date.
- Installed fresh Engine packages under `build/install/wiiu-gx2-ui-scroll` and
  `build/install/ps3-rsx-ui-scroll`, then configured independent
  `engine/tests/consumer` projects with the Proteus toolchain. Both the GX2 and
  RSX consumer executables compiled and linked.
- This is compile/link evidence. GX2/RSX pixels, clipping precision, scrollbar
  interaction on console, and target hardware/emulator behavior remain untested.

## v0.0.27 ItemList NodeUI vertical slice (2026-12-22)

- Added an ItemList node with row strings, bounded selected index, row-height
  validation, and a typed `item_selected(size_t)` C++ signal. Scene JSON accepts
  newline-delimited `items`, `selected`, and `row_height`; invalid selections
  are rejected. Serialized selection connections invoke a bound no-argument
  method while direct C++ listeners receive the selected index.
- Scene input supports pointer/touch row selection and up/down keyboard or
  mapped controller navigation after pointer focus. SDL2 draws themed rows,
  clipped text, and a focus outline.
- The Linux Engine build compiled `proteus-scene`, `proteus-scene-json`, and
  `proteus-ui-sdl2`. Linux software-render testing now checks a selected row's
  accent pixels and font-backed text clipping. `scene_json_runtime_load`,
  `scene_input_dispatch`, `wiiu_scene_input_routing`, and
  `scene_display_ui_routing` passed (4/4).
- Shared scene/JSON and renderer targets rebuilt with the relevant SDK
  compilers: GameCube and Wii `proteus-ui-gx`, Wii U `proteus-ui-gx2`, and PS3
  `proteus-ui-rsx`. All now include themed ItemList rows, row text, clipping,
  and focus outline drawing. These are compile/link results only.
- GX/GX2/RSX use at most 116 simultaneously visible per-row cache slots and
  return an explicit error for larger visible row counts. The complete list
  data is not capped; a ScrollBox can expose windows of a larger list. Linux
  software-render tests cover pixels. No console runtime output was tested,
  and Inspector authoring is open.

## v0.0.28 ItemList Workbench authoring (2026-12-22)

- Added ItemList to the child node picker and default properties, NodeUI layout,
  enabled/theme controls, item text, selected row, row height, and serialized
  `item_selected` connections. The ImGui scene preview draws the rows and
  highlights the selected index.
- Project feature detection marks UI and input requirements for ItemList and
  requires the font feature when the authored row text is nonempty.
- `project_manifest` passed (1/1) with new ItemList default and feature-table
  assertions. `proteus-gui` rebuilt, compiling `scene_preview.cpp`,
  `scene_inspector.cpp`, and `manager/core/project.cpp`.
- GUI interaction and saved/reloaded ItemList edits have not been manually
  exercised. The preview remains ImGui-backed; self-hosting in Proteus Engine
  remains future work.
- The complete Workbench CTest run passed 33/34 on its first pass; its nested
  Engine suite's loopback socket test hit the sandbox's `Operation not
  permitted` restriction. That same `network_tcp_framing` test passed alone
  with the permission required to bind the local ephemeral port, and the full
  nested `engine-native-test` then passed (1/1). The 42 other nested Engine
  tests passed in the restricted run.

## v0.0.29 TabContainer keyboard/controller navigation (2026-12-22)

- Clicking a tab header now gives that TabContainer navigation focus. Left and
  right keyboard or mapped controller actions move between pages, wrap at the
  ends, and use `set_current_tab`, preserving the `tab_changed` signal path.
  Moving focus to another control clears the tab navigation focus.
- Linux `scene_input_dispatch`, `wiiu_scene_input_routing`,
  `scene_display_ui_routing`, and `scene_json_runtime_load` passed (4/4).
- The complete Linux Engine CTest suite passed 41/41 with loopback permission
  enabled. In the restricted run, only the local TCP test failed because the
  sandbox denied binding; it passed when rerun with that permission.
- The changed `proteus-scene` target compiled and linked using the installed
  GameCube, Wii, Wii U, and PS3 SDK profiles. This is cross-compile evidence;
  no console input or visual behavior was tested on emulator or hardware.
- Tab labels and visible focus treatment remain incomplete.

## v0.0.30 TabContainer labels and focus rendering (2026-12-22)

- Tab headers render their page names when an SDL2_ttf font is configured.
  Clicking a header marks it as navigation-focused; SDL2 draws a light outline,
  while GX, GX2, and RSX use a brighter selected accent. SceneTree clears tab
  focus when focus moves to another control.
- `scene_input_dispatch`, `wiiu_scene_input_routing`, and
  `scene_display_ui_routing` passed (3/3). The SDL2 software-render test checks
  the selected page title and focused outline pixels.
- The GameCube/Wii `proteus-ui-gx`, Wii U `proteus-ui-gx2`, and PS3
  `proteus-ui-rsx` targets compiled and linked with their local SDK profiles.
  This does not establish console font availability or visual/runtime behavior.

## v0.0.31 HBoxContainer and VBoxContainer (2026-12-22)

- Added horizontal and vertical Control layout nodes with visible-child scene
  ordering, configurable padding/separation, custom minimum handling, and
  optional cross-axis fill. SceneTree hit testing and each renderer use the
  shared `resolve_control_rect` function; authored child properties are kept.
- Scene JSON tests cover loaded vertical and horizontal geometry plus invalid
  negative padding. Scene input verifies a click reaches the button at its
  container-computed rectangle. SDL2 software rendering checks two rows at
  their computed pixels. Focused scene input/display/JSON CTests passed (4/4).
- Workbench `proteus-gui` compiled; `project_manifest` passed (1/1) with the
  new node defaults and supported types. The Inspector exposes spacing, padding,
  and cross-axis fill, and the ImGui scene preview uses the layout for children.
- The complete Workbench CTest suite passed 34/34, including its nested
  Engine configure, build, and tests. The Linux Engine CTest suite passed
  41/41.
- GameCube/Wii `proteus-ui-gx` plus `proteus-scene-json`, Wii U `proteus-ui-gx2`
  plus `proteus-scene-json`, and PS3 `proteus-ui-rsx` plus `proteus-scene-json`
  compiled/linked. No console runtime or visual behavior was tested.
- Android NDK r30 `proteus-scene-json` compiled/linked. A fresh NXDK configure
  still fails CMake's compiler link check because `nxdk-link` cannot find host
  `lld`; Vita's configured `/opt/vitasdk` root is absent and PSPDEV is unset.
- Follow-up v0.32 adds per-child main-axis expansion, nested BoxContainer
  minimum-size propagation, and main/cross alignment. Linux/console compile
  and test evidence for this follow-up is recorded under v0.32 below.

## v0.0.32 NodeUI box sizing and alignment (2026-12-22)

- Added independent horizontal/vertical expansion flags. Expanded children share
  remaining main-axis space after minimums and separation; main alignment
  supports begin, center, end, and space-between. Cross alignment supports fill,
  begin, center, and end. Nested containers propagate content minimums including
  child minimums, padding, and separation. Inspector and scene preview expose
  and render the same settings; `fill_cross_axis` remains accepted for older
  scene files.
- Focused `scene_json_runtime_load` passed after adding vertical and horizontal
  expansion, cross fill, end alignment, space-between, and nested minimum-size
  assertions. Full Linux Engine CTest passed 40/41; only
  `network_tcp_framing` failed because sandbox policy denies binding a loopback
  port (`Operation not permitted`).
- Native Workbench GUI and CLI built successfully. Workbench CTest passed 32/33;
  its nested Engine test reports the same loopback-only failure. The other 42
  nested Engine tests passed, including the updated scene JSON test.
- GameCube and Wii GX UI plus scene JSON, Wii U GX2 UI plus scene JSON, and PS3
  RSX UI plus scene JSON targets compiled and linked. Android NDK scene JSON
  compiled and linked. These are cross-compile results only; no console or
  Android target runtime was launched.

## v0.0.33 Project-rooted resource browser (2026-12-22)

- Added `list_project_resources`, a host-side API that accepts a project root,
  a project-relative directory, and an Any/Image/Model/Audio/Video filter. It
  rejects absolute and parent-traversal directories, omits hidden entries and
  symlinks, keeps directories visible for navigation, and sorts directories
  before case-insensitively sorted files.
- Wired Inspector resource buttons to the filtered browser. Resource selection
  stores only a path relative to the project; typing or navigating outside the
  root returns the picker to the project root. Non-project SDK and folder
  selection keeps its existing absolute-path behavior.
- Native `proteus-gui` and `project_manifest_test` compiled. Focused
  `project_manifest` passed 1/1, covering filters, folder ordering, hidden
  entries, case-insensitive extension matching, and traversal rejection.
- This is host Editor resource browsing, not a portable runtime FileDialog Node.
  Target runtime file enumeration and an Engine-backed Editor viewport remain
  open.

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

## Optional Lua target dependency probe (2026-12-14)

The Engine now has the opt-in `PROTEUS_ENGINE_ENABLE_LUA` CMake option. It
fetches the official Lua 5.4.9 archive into the Engine binary directory's
`_deps` folder, verifies its pinned SHA256, builds the modular upstream C
sources as `Proteus::proteus-lua`, and exports its public headers. The option
is off by default. The portlib manifest records the same upstream archive and
hash so SDK builds can use the pinned source independently of an installed
Lua package. Host Editor dependency caches also live under `_deps`.

On this Linux host, CMake fetched and verified Lua 5.4.9, compiled and linked
the `proteus-lua` target, and linked the Engine's C++ Lua runtime test. The
all eight Engine CTests passed, including `lua_runtime` evaluating
`return 6 * 7` as 42. The linker reports Lua's upstream `tmpnam` warning from
`loslib.c`; no Lua test failure resulted. The Workbench GUI target built with
no pending Ninja work, and its `portlib_repos` CTest passed.

The full Linux Engine build completed with Lua enabled. The Engine installed
into a staging prefix, and an independent `lua` probe found
`Proteus::proteus-lua` through `find_package` and linked successfully. Target
executables are never run on the host.

The GameCube, Wii, and Wii U SDK prefixes have no Lua package, so the pinned
source was compiled directly with each SDK compiler. The PS3 attempt first hit
a stale ABI fingerprint in its workspace; repeating it with a fresh binary
directory and workspace configured and built successfully. A C++ consumer
compiled and linked against the newly built archive on all four platforms.
For devkitPPC C++ consumers, the probe defines `__STDC_LIMIT_MACROS` before
including Lua headers so the SDK limits headers expose `LLONG_MAX`. PS3 uses
the `LUA_USE_C89` integer selection to work around GCC 7's header mode.

For original Xbox, the normal CMake compiler check cannot link because the
installed `nxdk-link` script cannot find `lld`. Setting
`CMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY` allowed a library-only configure.
Lua 5.4.9 compiled and archived as `liblua.lib`, and the C++ consumer compiled.
Its executable link failed at the same missing `lld` dependency. `LUA_USE_C89`
is applied to the nxdk Lua target and consumer to avoid unavailable `_popen`,
`_pclose`, `_fseeki64`, and `_ftelli64` CRT calls; Lua's `io.popen` remains
unsupported on this target. This is a compile result, not a linked Xbox
application result.

PS3's SDK prefix contains Lua 5.4.5 headers and `liblua.a`; CMake's `FindLua`
found both with the PS3 PPU toolchain. The C++ probe exposed a header
configuration issue: GCC 7's C++ mode does not define `LLONG_MAX` as this Lua
configuration expects. Defining `LUA_USE_C89` makes the header compile, and a
static assertion confirms the PS3 Lua integer remains 64-bit. Compilation
passes, but linking fails: the SDK archive includes both `onelua.c.obj` and
the per-module Lua objects, which define the same symbols (including `main`).
Thus the existing PS3 Lua package is detected but not link-usable as-is. No
target executable was run. Rebuild Lua from the pinned upstream source or
repair the PS3 port recipe to archive one implementation form only, then
repeat the link probe. The SDK package's pkg-config metadata calls the library
`lua-wiiu`, while its installed path is PS3 PPU; this naming mismatch also
needs cleanup in the port recipe.

The installed PS3 archive probe that exposed duplicate definitions can be
reproduced with:

```sh
cmake -S tests/console-render -B build/lua-probe-ps3 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
  -DPROTEUS_PLATFORM=ps3 -DPROTEUS_WORKSPACE="$PWD/build/lua-workspace-ps3" \
  -DPROBE=lua -DCMAKE_BUILD_TYPE=Release
cmake --build build/lua-probe-ps3 --parallel 2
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

## Textured OBJ sample and Android APK template (2026-12-14)

The Engine rebuilt and installed into the repository-local staging prefix
`build/render-stage`, then `templates/proteus-game-testbed` configured and
compiled against that install. With SDL's dummy video/audio drivers, the
three-frame sample run loaded the mascot PNG, rendered the font, queued WAV
audio, loaded the 12-triangle OBJ mesh, and submitted its animated textured 3D
geometry using SDL's software renderer. This validates the sample and bridge
call path; the dummy renderer output was not visually inspected and is not
console or hardware evidence. The current bridge still has painter-order 3D
sorting without depth buffering or clipping.

The Workbench CLI and GUI rebuilt with Linux folder export, Android sample APK
export, Android ABI-specific build directories/sysroots, and the Android ABI/API
controls. The Android Gradle template and export action are present but were
not run. The host has the Android NDK r25b CMake toolchain, but no Gradle
executable, Android 35 SDK platform, or SDL2 `android-project` Java sources;
APK creation and device/emulator behavior remain unverified.

The bundled testbed now has a schema-valid `proteus.project` and can be selected
as the Editor project. Its `proteus_app` CMake target outputs
`proteus_game_testbed` for desktop/console builds and `libmain.so` for Android.
The existing Editor export service then staged these sample artifacts:

- Linux: executable folder with assets, scenes, and the project manifest.
- Wii: `boot.dol` Homebrew Launcher folder with icon, metadata, and assets.
- Wii U: `app.elf` Homebrew Launcher folder with icon, metadata, and assets.
  WUT did not produce an RPX, so WUHB was not emitted.
- PS3: SELF homebrew folder with icon and assets. The PS3 PKG path was not
  exercised for this sample in this slice.

The cross-builds used fresh `/tmp/proteus-render-<platform>-repo` Workbench
roots and repository sources via `PROTEUS_DATA_DIR=$PWD`:

```sh
PROTEUS_DATA_DIR="$PWD" PROTEUS_WORKSPACE=/tmp/proteus-render-wiiu-repo \
  build/proteus-gui/manager/cli/proteus engine-sample-build wiiu \
  --name proteus-game-testbed --jobs 2
PROTEUS_DATA_DIR="$PWD" PROTEUS_WORKSPACE=/tmp/proteus-render-wiiu-repo \
  build/proteus-gui/manager/cli/proteus export-homebrew wiiu \
  --name proteus-game-testbed --source "$PWD/templates/proteus-game-testbed" \
  --export-format homebrew --jobs 2
```

Equivalent engine-sample-build and export-homebrew commands completed for Wii
and PS3; Linux `export-desktop` completed against the staged native Engine.
devkitPPC 16.2.0 compiled the Wii/Wii U Engine and sample; PS3 PPU GCC 7.2.0
compiled the Engine and sample. Wii U's first sample link failed because the
devkitPro SDL2_ttf config omitted Brotli decoder archives; Proteus now adds
those SDK archives for both Wii and Wii U, and the retry linked. PS3 GCC 7.2.0
did not provide the `std::stoi` API used in the first OBJ reader revision; the
reader now parses indices without that library call, and the PS3 retry linked.
The devkitPro SDL2_image and SDL2_net CMake configs still warn that their
shared-library targets are converted to static on console; builds completed.
All console evidence ends at compile/link/package generation. No console
emulator or hardware run was performed.

## Static glTF importer slice (2026-12-14)

Added the Engine `Proteus::proteus-gltf` target, using cgltf v1.15 at exact
commit `360db1a95480fe102ae9c69b27c5d101167ff5ba`. The Engine build supports a
local `PROTEUS_CGLTF_SOURCE_DIR` checkout or normal FetchContent retrieval into
`_deps`; cgltf's MIT license is installed with the Engine package. The importer
parses/validates glTF and GLB, loads embedded and external buffers, preserves
the default scene's node hierarchy and local transforms, unpacks static
triangle/strip/fan positions, normals, UVs, colors and indices, and exposes
metallic-roughness factors with external base-color image paths. It rejects
unknown required extensions. The testbed fixture now maps UVs to the sibling
mascot PNG and imports geometry for its SDL draw path.

Compile evidence: fetched the pinned repository to `/tmp/proteus-cgltf-src`,
configured and built the Engine importer, installed it to
`/tmp/proteus-gltf-prefix`, then configured and compiled the testbed against
that installed package. Cross-target builds also compiled and linked the
Engine importer and testbed for Wii, Wii U, and PS3 using the available
devkitPPC/PS3Dev SDKs and Proteus workspace installs. The `--engine-option`
allowlist now accepts the Engine's local cgltf source override and explicit
GLTF feature switch. PS3's GCC 7.2 standard library did not expose
`std::to_string` in this configuration; importer errors now use portable fixed
messages. The initial PS3 compile failed on those calls, and the retry passed.

The console CMake packages emit development warnings where SDL2 image/network
or SDL2 themselves declare shared targets for static-only console targets.
The relevant builds completed after CMake's static substitution. This warning
deserves package metadata cleanup, but was not a glTF importer failure.
Commands used for the Linux build:

```sh
cmake -S engine -B build/gltf-engine \
  -DPROTEUS_CGLTF_SOURCE_DIR=/tmp/proteus-cgltf-src \
  -DPROTEUS_ENGINE_BUILD_TESTS=OFF -DPROTEUS_ENGINE_BUILD_EXAMPLES=OFF \
  -DCMAKE_INSTALL_PREFIX=/tmp/proteus-gltf-prefix
cmake --build build/gltf-engine --parallel 2
cmake --install build/gltf-engine
cmake -S templates/proteus-game-testbed -B build/gltf-sample \
  -DCMAKE_PREFIX_PATH=/tmp/proteus-gltf-prefix -DCMAKE_BUILD_TYPE=Debug
cmake --build build/gltf-sample --parallel 2
```

The sample/importer were compiled and linked on Linux, Wii, Wii U, and PS3; the
model was not loaded or visually inspected at runtime on any target. No Android
importer/APK build was run.
The importer does not decode embedded images, implement PBR shading, animation,
skinning, morph targets, compressed mesh extensions, or non-triangle line/point
primitives. The existing SDL renderer remains painter-order only, so general
3D occlusion is not yet correct.

## Refreshed mascot and startup splash (2026-12-14)

Added the generated transparent Proteus Engine mascot as
`templates/proteus-game-testbed/assets/icon.png`, refreshed the editable SVG
wordmark and embedded 16x16 Workbench icon to match its red/charcoal/ivory
palette, and configured the sample to show the mascot centered on a dark
background for 1.4 seconds on launch. `--no-splash` bypasses it. The launcher
export path already prefers `assets/icon.png` when creating platform icons.

The updated sample compiled and linked on Linux, Wii, Wii U, and PS3; assets
were installed into each temporary Proteus workspace prefix. The host GUI
target also rebuilt with the changed embedded icon. These builds prove the
SDL2 startup path compiles for those SDKs, not that the splash was visually
validated on a display, emulator, or console. No Android APK build or GUI icon
runtime inspection was performed.

## Proteus scene document builder (2026-12-14)

Added a schema-v1 Proteus scene document model to the host project service and
Editor workflow. It supports `Node`, `Node2D`, `Node3D`, and `Control` roots,
bounded child trees, string node properties, safe project-relative scene paths,
and atomic saves. The Editor can create a scene, make it the project's main
scene, add child nodes, select/rename/change node types, save, and reopen it.
The GUI and shared host service compiled with `cmake --build
build/proteus-gui --target proteus-gui --parallel 1`. No interactive GUI,
scene-file round-trip, malformed-file, or schema-validator run was performed.
The Editor scene document remains separate from live Engine objects and its
viewport is not a runtime preview. Runtime scene JSON loading was added later;
Editor transform manipulation, stable IDs, reparent/reorder, resource lifecycle,
and undo/redo remain open.

## Node inspector anchors and TextureRect display controls

The Node Inspector now edits UI position, size, normalized anchors, pixel
offsets, and custom minimum size with numeric fields. TextureRect offers a
project-relative image chooser and four display modes. The SDL2 UI renderer
resolves anchors against its parent/viewport and implements the aspect modes;
native GX2 and RSX adapters were added later for the supported scene subset.
AudioStreamPlayer can store an output route and controller ID; the SDL backend
explicitly rejects non-main routes because native controller-speaker adapters
are not implemented.

- Host Editor rebuilt successfully after the inspector changes.
- Linux Engine rebuilt successfully with the updated SDL2 UI renderer.
- Wii, Wii U, and PS3 Engine builds completed with glTF disabled. A first
  incremental build attempted to fetch cgltf and failed because the environment
  could not resolve github.com; reconfiguring those build directories with
  `-DPROTEUS_ENGINE_ENABLE_GLTF=OFF` allowed the builds to complete.
- The same Engine targets rebuilt after adding shared anchor resolution and
  explicit audio-route metadata.
- No emulator or hardware video playback test was run. Console video adapters
  remain unavailable in Proteus; research and platform-specific next steps are
  recorded in `docs/video-media-strategy.md`.

## Android NDK environment discovery and compile probe

Configured a fresh Engine build without `PROTEUS_SDK_ROOT`, using the existing
`ANDROID_NDK_ROOT=/home/topher/bin/android-ndk-r25b` environment variable. The
Proteus dispatcher resolved
`/home/topher/bin/android-ndk-r25b/build/cmake/android.toolchain.cmake`, selected
the NDK Clang 14 compiler for `arm64-v8a` / Android API 24, and compiled and
linked the Engine core and scene libraries. SDL2 was not found for this NDK
profile, so this does not verify the SDL-backed runtime, sample APK, Gradle
packaging, or device execution. The first probe also confirmed that a custom
`PROTEUS_WORKSPACE` is needed in the restricted build environment; the normal
default remains `~/.local/proteus`.

Repeated the probe in a fresh `build/android-ndk-root-audit` directory with
`ANDROID_NDK_ROOT` set and the other NDK aliases unset. The Proteus wrapper
resolved the SDK's `build/cmake/android.toolchain.cmake`, selected Clang 14.0.6,
and compiled `proteus-engine`, `proteus-scene`, and
`proteus-input-android` for arm64-v8a / API 24. The manager's
`sdk_discovery_test` also passed. This verifies CMake toolchain discovery and
static library compilation only; SDL2-backed application linking, APK
packaging, and device sensor delivery remain unverified.

## Native regression check and SDL2 SDK fixture update (2026-12-15)

Rebuilt the native Engine and ran its complete CTest suite: 18/18 passed. The
manager build and 15-test suite exposed that `find_sdl2_target_prefix` still
used a minimal SDL header predating the bridge's event/controller API. Replaced
that inline stub with an isolated test fixture header and static library that
model the SDL surface consumed by the bridge. The focused test then passed.
After the fixture update, the full manager CTest suite passed 15/15, including
the target-prefix bridge link and nested native Engine configure/build/test.

## Platform-scoped scene export filtering

Added `WiiUGamePadViewport` to the Editor's child-node choices and scene schema.
Export staging removes this node and its child subtree from non-Wii-U scene
documents; Wii U staging preserves it. Other scene nodes can use the
`requires_platform` string property for the same exact-target rule. This only
filters packaged scene metadata: no runtime scene loader or Wii U DRC renderer
is claimed.

- `proteus-gui` and manager core rebuilt successfully.
- `ctest --test-dir build/proteus-cli -R project_manifest --output-on-failure`
  passed. The fixture verifies Linux omits the Wii U and Android subtrees while
  Wii U retains its own viewport subtree and omits Android-only content.
- No Wii U GamePad hardware or emulator presentation/audio test was run.

## M1 resolved toolchain fingerprint

The public dispatcher now preserves an existing `CMAKE_PROJECT_INCLUDE` hook
and writes `proteus-toolchain-fingerprint.txt` after `project()` enables C/C++.
The record includes normalized target, ABI/profile, SDK and vendor toolchain
paths, sysroot, compiler paths, compiler IDs/versions, and a SHA-256 over that
configuration. It is a build-directory diagnostic, not an installed package
file. Nested `try_compile` configurations do not emit competing records.

- `ctest --test-dir build/proteus-cli -R toolchain_paths_and_idempotence
  --output-on-failure` passed. The fixture uses SDK/toolchain/workspace paths
  with spaces, checks the preexisting project hook still runs, reads the
  fingerprint contents, builds a linked static consumer, and checks that a
  missing SDK fails explicitly.
- The same fixture now also reconfigures a `release` Proteus overlay with
  `CMAKE_BUILD_TYPE=Release` successfully, then confirms that an actual
  `PROTEUS_PROFILE=debug`/Release mismatch is rejected. The focused rerun
  passed after normalizing the profile comparison case-insensitively.
- Sample resolved fingerprint hash:
  `5c5f3dd3d2eab561f5341082387011d63cfd6c6e8bb294d2cd97af3a7aebcfab`.
- Full manager/Engine CTest run passed 15/15 tests in 500.92 seconds after the
  native Engine fixture was made offline-safe by disabling optional cgltf
  fetching in that generic smoke test. The earlier run passed 13/15; its only
  failures were the expected cgltf Git fetch attempts with DNS unavailable.

## Runtime value types, scene nodes, and SDL2 UI (2026-12-14)

Added Proteus-owned C++17 `Vector2/3/4` math helpers, packed value arrays,
`Array`, insertion-ordered `Dictionary`, the first dynamic `Variant` subset,
component attachments, and a parent/child `Node` tree. Added `NodeUI`,
`TextureRect`, `Button`, `AudioStreamPlayer`, `VideoStream`, and
`VideoStreamPlayer`, plus the `proteus-scene` and `proteus-ui-sdl2` Engine
targets. The SDL2 UI layer draws image-backed `TextureRect` and text Buttons,
and dispatches pointer/touch coordinates. The testbed `--menu` sample creates
logo, Start/Exit, and WAV player nodes; the Editor scene document is not yet
loaded by the Engine.

- Linux Release Engine configured, compiled, installed, and the sample linked
  against the installed package. `SDL_VIDEODRIVER=dummy
  SDL_AUDIODRIVER=dummy ./build/proteus-menu-linux/proteus_game_testbed --menu
  --frames 5` exited 0 after loading the mascot and font, constructing/rendering
  the menu, and starting WAV playback.
- Wii and Wii U Release Engines compiled/installed; the sample linked as
  32-bit big-endian PowerPC ELFs with devkitPPC GCC 16.2.0.
- PS3 Debug Engine compiled/installed; the sample linked as a 64-bit big-endian
  PowerPC ELF with PS3Dev PPU GCC 7.2.0. This build used
  `PROTEUS_ENGINE_ENABLE_GLTF=OFF` because the pinned cgltf checkout was not
  available offline.
- Engine and sample cross builds stop at compile/link/artifact inspection.
  Wii/Wii U/PS3 menu output, SDL accelerated rendering, controller mapping,
  and audio output have not been run on an emulator or device. Wii U and Wii
  have SDL2_mixer in the selected SDK; PS3 has no mixer target and uses the
  SDL2 queued WAV path. MP3 needs a target mixer/decoder. FFmpeg was disabled;
  video is unavailable on these profiles.
- Host `proteus-gui` also rebuilt successfully after adding the new scene node
  choices and resource-path inspector fields. No interactive UI check was run.

This is not full Godot type/Variant compatibility, not an archetype ECS, and
not runtime loading of the Editor's scene JSON. Native GX/GX2/RSX UI renderers
and asynchronous audio/video stream players remain open.

## SDL2 input event C ABI (2026-12-14)

Added `proteus/input.h` and `proteus_sdl2_poll_event` for a first portable event
slice: quit, keyboard, mouse, touch, SDL GameController buttons/axes, joystick
hot-plug/buttons/axes. The ABI carries session-local SDL instance IDs; touch
payloads retain separate device and contact IDs. Axis values are clamped to
`[-1, 1]`. `poll_quit` now peeks only quit events so it does not drain other
queued input.

- Native Engine CTest passed 8/8, including a synthetic keyboard event, SDL
  virtual joystick add/axis events, axis normalization, invalid output pointer,
  and preserving a mouse event while polling quit.
- Wii, Wii U, and PS3 Engine SDL support archives recompiled with their installed
  SDK toolchains after the input bridge change. This is compile evidence only;
  no consumer relink, controller hardware, emulator, motion, hot-plug hardware,
  or touch device was tested. Touch translation is implemented but not covered
  by the SDL dummy-driver test because SDL filters synthetic finger events
  without a touch device.
- This is not a controller profile/action-map service. Sensor APIs, mappings,
  remapping, rumble, speaker routes, Android NDK sensors, and native WPAD, VPAD,
  and `cellPad` adapters remain open.

## SceneTree input actions and sample menu integration (2026-12-14)

Added portable up/down/left/right/accept/cancel action values to the SDL2 input
payload, with shared SDL key, GameController button, and vertical-axis mapping
functions. `SceneTree` now focuses its first enabled visible button, moves focus
on directional actions, activates on accept, and dispatches mouse/touch clicks.
The SDL2 UI renderer highlights focus. The C++ testbed menu now adapts SDL
keyboard, mapped GameController, raw joystick, mouse, and touch events into that
same SceneTree path; separate menu-only focus/activation branches were removed.

- The native Release Engine built and passed CTest 9/9. Scene input checks use
  explicit failure conditions (not `assert`, which Release disables).
- The Engine package installed to a temporary prefix; the menu template
  configured and linked against it. `SDL_VIDEODRIVER=dummy
  SDL_AUDIODRIVER=dummy ./build/proteus-menu-input/proteus_game_testbed
  --menu --no-splash --frames 5` exited 0, rendered five software frames, and
  started its WAV sample.
- Wii, Wii U, and PS3 Engine builds compiled the updated SDL input, SceneTree,
  and SDL2 UI archives. The installed Engine package was then consumed by clean
  sample configure/link builds for all three targets. The resulting artifacts
  were 32-bit big-endian PowerPC ELFs for Wii/Wii U and a 64-bit big-endian
  PowerPC ELF for PS3. No console sample was run or packaged, and no physical
  controller was tested. The keyboard/gamepad menu path is covered by the
  SceneTree test and SDL mapping checks, not hardware evidence.

## Bounded runtime scene JSON loader (2026-12-14)

Added optional `Proteus::proteus-scene-json` using JsonCpp. Schema version 1
loading constructs the runtime-supported Node, Node2D, Node3D, Control,
TextureRect, Button, Label, AudioStreamPlayer, and VideoStreamPlayer classes. It keeps
unconsumed string properties, rejects unsupported node types and invalid
properties, rejects absolute or parent-traversing media paths, and enforces
16 MiB / 128-level / 10,000-node bounds. The testbed `--menu` path loads the
checked-in `scenes/main.scene.json`; `--scene` and `--resource-root` allow an
alternate scene and resource base. Builds without this optional package keep
the C++ fallback menu.

- Native Release Engine build passed; CTest passed 10/10 including malformed
  vectors, unsupported classes, traversal, wrong schema version, and size
  bounds.
- Installed Engine package consumer configured and linked. Running
  `SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
  ./build/proteus-scene-json-sample/proteus_game_testbed --menu --no-splash
  --frames 5` loaded the JSON menu and started WAV playback.
- Wii and Wii U Engine builds compiled `proteus-scene-json` against devkitPro's
  shared `/opt/devkitpro/portlibs/ppc` JsonCpp package. The testbed linked for
  both targets as 32-bit big-endian PowerPC ELF. PS3 Engine and testbed builds
  still compile/link, but its current `/home/topher/bin/ps3dev/portlibs/ppu`
  prefix exposes json-c rather than a JsonCpp CMake package, so PS3 uses the
  C++ fallback and has no runtime JSON scene loader.
- No Wii/Wii U/PS3 execution, controller check, package build, or hardware test
  was performed. The Android SDL APK path is also unverified; the current
  file-based scene loader is not wired to SDL Android APK asset RWops.

## Runtime Label and starter scene compatibility (2026-12-15)

Added the runtime `Label` node and SDL2_ttf text rendering. The project
initializer now creates a `Control` scene using runtime-supported `TextureRect`,
`AudioStreamPlayer`, `Label`, and `Button` nodes. It uses the loader's `texture`
and `stream` resource fields; the prior generated `Window`/`Sprite2D` nodes and
`resource` fields could not be loaded by the runtime. The checked-in testbed
scene includes a title Label.

- `project_manifest` and `scene_json_runtime_load` passed; the SDL UI display
  routing test passed. The installed package testbed configured earlier was
  rebuilt and ran five dummy-driver frames with `--menu`; it reported that the
  scene loaded and WAV playback started.
- `proteus-scene-json` and `proteus-ui-sdl2` compiled for Wii, Wii U, and PS3.
  These are compile/archive results only; text appearance, target font ports,
  audio output, full sample linking, and hardware execution remain unverified.

## Generated project main-scene startup

When the installed Engine exports scene JSON, SDL UI, SDL2_image, and SDL2_ttf
targets, generated projects now load `scenes/main.scene.json` through SDL_RWops,
set up the bundled font, render the loaded UI scene, and start its first
autoplay `AudioStreamPlayer`. Keyboard, mouse/touch, GameController, and
joystick events are translated and sent to `SceneTree`; the starter Start and
Exit buttons have callbacks. Generated CMake stages both `assets/` and
`scenes/`; it initializes SDL audio on demand so an unavailable audio device
does not prevent the display from opening, and disposes renderer-owned
resources before destroying SDL.

- `project_manifest` checks scene feature detection, staged scene files, audio
  initialization, and generated load/render code.
- Generated a fresh project with `proteus --init`, configured and compiled it
  against an independently installed Engine package, then ran
  `SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./proteus_app --frames 5`.
  It exited 0 and logged the loaded scene and started autoplay audio.
- `SceneTree` keyboard/controller navigation, pointer activation, and button
  callbacks are covered by `scene_input_dispatch`. The generated app now uses
  `proteus_sdl2_translate_event`, the Engine's shared SDL-to-C-input translator.
  Synthetic keyboard, pointer, touch, and controller event translation tests
  pass, and the generated app compiles; no synthetic event has yet been
  injected through its complete process, and no physical console controller
  was tested.
- `input_sdl2_c_abi` exercises the shared direct translator with constructed
  SDL keyboard, mouse, touch, and GameController events, plus null and unknown
  event cases. A fresh generated project linked and ran for five frames with
  Linux dummy video/audio drivers, loaded its scene, and started its WAV. The
  same generated source configured and linked as a Wii PowerPC ELF using
  devkitPPC 16.2 and the installed Wii Engine package. This proves the shared
  ABI and consumer compile/link; full-process synthetic input and console
  execution remain unverified.
- The CMake fallback still builds when scene JSON/UI/image/font targets are not
  all installed. Android APK asset packaging and console execution are not
  verified by this Linux run.
- A fresh generated project configured against the scene-capable installed
  Linux Engine and ran with SDL dummy drivers for five frames. It loaded the
  main scene and started its WAV audio. A Wii generated-project configure and
  link also passed with devkitPPC 16.2 and the devkitPro Wii SDL2 portlibs; the
  output is a statically linked PowerPC ELF. Its SDL2_mixer/SDL2 archives are
  wrapped in a GNU linker rescan group to resolve the mixer port's static
  dependency. This is compile/link evidence only; it was not run in Dolphin or
  on hardware.
- Full native CTest suites passed after this change: Engine 21/21 and Workbench
  15/15.

### PS3 JsonCpp source build follow-up

The earlier PS3 limitation is resolved at compile/link time. Engine CMake now
accepts `PROTEUS_JSONCPP_SOURCE_DIR`, verifies that the checkout identifies as
JsonCpp 1.9.6, builds its three library translation units into
`Proteus::proteus-scene-json`, and installs the upstream license. For PS3, the
Engine applies a local `snprintf` compatibility header to those source files;
no SDK directories or upstream sources are modified. When a vendor
`JsonCpp::JsonCpp` package exists, it remains preferred.

- Configured `build/audit-ps3-engine` with the cached pinned JsonCpp 1.9.6 source
  checkout; `proteus-scene-json` compiled and linked with PS3Dev PPU GCC 7.2.
- Installed that Engine package and rebuilt
  `build/audit-ps3-menu-release`; the PS3 testbed linked successfully as a
  statically linked 64-bit big-endian PowerPC ELF. `powerpc64-ps3-elf-nm -C`
  confirmed `proteus::load_scene_json_file` and JsonCpp parser symbols are
  present in the executable.
- Native CTest remains 10/10. PS3 target execution and JSON scene parsing on
  console hardware remain unverified. Source builds require the caller to
  supply the pinned checkout; CMake does not fetch it automatically yet.

## GX fixed-function colored 2D geometry (2026-12-14)

Added opt-in `PROTEUS_ENGINE_BUILD_GX_2D` support to the native GX target.
`proteus_gfx_gx_draw_triangles_2d` accepts indexed `ProteusGfxVertex2D` data,
sets a pixel-space orthographic projection, and submits vertex colors through
GX's fixed-function vertex/channel/TEV pipeline. It requires caller-initialized
libogc GX and an open EFB frame; the API documents its state clobbers. It does
not implement texture sampling, blending, depth, clipping, state restoration,
or presentation. GX2 and RSX remain clear-only.

- Built `proteus-gfx-clear` with `PROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON` and
  `PROTEUS_ENGINE_BUILD_GX_2D=ON` for Wii and GameCube using devkitPPC GCC
  16.2.0.
- Linked `proteus_gx_geometry_link_probe` for both targets. Both outputs are
  32-bit big-endian PowerPC ELFs; `powerpc-eabi-nm` confirms the archive exports
  `proteus_gfx_gx_draw_triangles_2d` and `proteus_gfx_get_capabilities`.
- This is compile/link evidence only. No target code was run and no GX frame
  was captured; visual correctness, presentation integration, and hardware
  behavior remain unverified.

## Android scene JSON and APK asset reader (2026-12-14)

The testbed scene reader now uses `SDL_RWops` with an explicit 16 MiB bound and
full-read/close checks instead of `std::ifstream`. On Android, it opens
`scenes/main.scene.json` relative to the APK asset root; packaged media paths
remain relative to that root. Desktop builds keep their executable-relative
scene and resource paths.

- The Proteus Engine core, scene tree, and source-built JsonCpp 1.9.6
  `proteus-scene-json` archive compiled for Android arm64-v8a with NDK r25b
  (`android-24`). The installed SDK prefix did not provide JsonCpp, so this
  used the pinned checkout through `PROTEUS_JSONCPP_SOURCE_DIR`.
- Installed that Engine package and configured/compiled/linked an independent
  Android arm64-v8a consumer of `Proteus::proteus-scene-json` without an
  external JsonCpp CMake package.
- Rebuilt and ran the Linux menu with SDL dummy drivers; SDL_RWops loaded the
  scene and the WAV asset for five frames.
- Android SDL2, the SDL Android Java project, Gradle, and the API 35 platform
  are missing in this workspace, so the APK template could not be linked or
  launched. APK asset behavior remains an intended path, not verified runtime
  evidence.

## Linux OpenGL 3.3 reference renderer (2026-12-14)

Added optional `Proteus::proteus-gfx-opengl`, an SDL-window-bound GL 3.3 core
renderer. Its C ABI owns the `SDL_GLContext`, while the caller owns the SDL
window. The renderer supports RGBA8 textures, indexed vertex-colored/textured
2D triangles in top-left pixel coordinates, MVP 3D triangles with depth test,
optional alpha blending, clear, and buffer swap. It is an explicit reference
subset, not a compatibility implementation for arbitrary OpenGL applications.

- Native Engine build produced `libproteus-gfx-opengl.a`.
- `gfx_opengl_reference` passed under SDL's offscreen driver and Mesa. It
  rendered colored 2D, textured 2D, and 3D MVP triangles, verified depth
  ordering and alpha-blended RGB output, rejected an out-of-range index, then
  checked pixels with `glReadPixels`.
- Installed the Engine package and built/ran an independent consumer against
  `Proteus::proteus-gfx-opengl`; the external pixel test passed.
- Native CTest passed 11/11 after extending the renderer checks. No physical
  GPU or console execution is claimed.

## Wii U GX2 shader asset build hook (2026-12-14)

The devkitPro WUT tree provides GX2 headers and link libraries but no
`glslcompiler` executable. [CafeGLSL's upstream documentation](https://github.com/Exzap/CafeGLSL)
describes offline `-vs`/`-ps`/`-o` compilation to a GFD `.gsh` file and recommends
compiling shader stages together so they share GX2 uniform mode. Proteus now
has an opt-in `PROTEUS_ENGINE_BUILD_GX2_SHADER_ASSETS` step, restricted to Wii U
cross builds and an explicit absolute host compiler path. It compiles a small
color passthrough pair in uniform-block mode and installs the `.gsh` plus a
manifest recording compiler and source SHA-256 values. This build step does
not execute during CMake toolchain evaluation and does not bundle CafeGLSL.

- Configured the existing Wii U Engine build with the option enabled and an
  authored fixture executable implementing the documented CLI arguments.
- `proteus-gx2-shader-assets` passed; output and manifest were generated. This
  validates CMake dependency/argument/artifact wiring only. The `.gsh` from
  this check is a text fixture, not a GPU shader binary.
- The real CafeGLSL compiler is absent from the installed SDK, so authentic
  shader compilation, WUT shader loading, rendered pixels, and Wii U hardware
  validation remain open.

### CafeGLSL host compiler release discovery (2026-12-20)

CafeGLSL's `v1.0.0-rc1` release now publishes a Linux x86_64 host bundle with
SHA-256 `fdbd561539080f1db74ec3f248edee4e1988d329a4d20f2273c72adf55015f97`.
The release also has a separate Wii U library asset; Proteus's offline shader
packaging needs only the host executable and must not link that library into
the Engine. `recipes/tool_manifest.json` now records the host asset as
catalog-only. It was not downloaded or run. Real `.gsh` generation, WUT
loading, pixels, and hardware execution remain unverified.

The host-tool catalog is now validated by `tool_catalog_test`, and the CLI
command `proteus tool-list [PLATFORM]` prints its read-only entries. A first
CLI smoke test found that an older installed data directory was selected even
though it lacked the new tool manifest; the resource-directory check now
requires both SDK and host-tool manifests before preferring an installed copy.
The native CLI rebuilt, `tool-list wiiu` showed the pinned CafeGLSL release,
and `tool_catalog` plus `portlib_repos` passed. The complete host CLI CTest run
then passed 19/19 top-level tests, including the nested Engine test suite. A
follow-up CLI JSON mode was parsed with Python's JSON parser, and the
`tool_catalog_cli_json` CTest smoke check passed. No tool was downloaded or
executed.

## Wii U GX2 indexed triangle adapter (2026-12-14)

Added optional `Proteus::proteus-gfx-gx2`, a narrow WUT adapter that prepares
a caller-loaded `WHBGfxShaderGroup` for the `aPosition`/`aColor` layout and
submits indexed, clip-space colored triangles. Reusable mesh handles copy
vertex/index data into GX2R-managed buffers, provide explicit destroy calls,
and report actual GX2R allocation bytes. The caller still owns WUT/GX2
initialization, GFD loading, target/viewport/depth/blend state, shader-group
lifetime, synchronization, and presentation. `proteus_gfx_get_capabilities()`
continues to report only color clear; the renderer is a separate experimental
target.

- Enabled `PROTEUS_ENGINE_BUILD_GX2_RENDERER` with devkitPPC GCC 16.2.0 and
  WUT, then built and linked `proteus-gfx-gx2` plus
  `proteus_gx2_geometry_link_probe.elf` as 32-bit big-endian PowerPC ELFs.
- Installed the Engine package and configured/built a separate Wii U CMake
  consumer against `Proteus::proteus-gfx-gx2`; the consumer linked to a
  statically linked 32-bit big-endian PowerPC ELF.
- Rebuilt and relinked the adapter and independent package consumer after
  adding GX2R mesh create/destroy, size accounting, and draw calls.
- These are compile/link checks. Neither ELF was executed, no authentic
  CafeGLSL `.gsh` was generated, and no pixel output or hardware behavior has
  been verified.

## Wii U GX2 RGBA8 textured mesh slice (2026-12-14)

Extended the experimental GX2 adapter with additional shader pairs and C ABI
functions for caller-loaded textured shader groups, GX2 RGBA8 texture upload,
texture destruction/byte accounting, and textured draws using GX2R-managed
meshes. Texture creation accepts row-pitched RGBA8 pixels and allocates
linear-aligned GX2 surface storage. Color and texture data share the Engine's
3D vertex layout. A state setter configures viewport/scissor, full-Z clipping, depth test/write,
and source-alpha blend for color target 0. Two further shader pairs and draw
calls accept column-major MVP matrices through a `ProteusTransforms` vertex
uniform block. Render target setup, GPU synchronization, presentation, and
complete resource lifetime management remain caller-owned.

- Clean-built and linked `proteus-gfx-gx2` and
  `proteus_gx2_geometry_link_probe.elf` with devkitPPC GCC 16.2.0 and WUT.
- Installed the updated Engine package and clean-built the independent Wii U
  `Proteus::proteus-gfx-gx2` consumer. Both outputs are statically linked,
  32-bit big-endian PowerPC ELFs; neither was executed.
- Rebuilt the adapter's compile/link probe and refreshed the installed consumer
  after adding the render-state setter; both resolve the new C ABI symbol.
- Rebuilt the Wii U adapter and link probe after adding the MVP color and
  textured entry points. Shader source and uniform layout were compile-checked
  as CMake inputs, not run through CafeGLSL.
- Re-ran the opt-in shader target with the local fixture and confirmed its
  manifest reports four shader pairs and records the MVP vertex-source hashes.
  Its `.gsh` remains fixture text.
- Re-ran `proteus-gx2-shader-assets` with the local argument-recording fixture.
  The generated manifest lists two pairs and hashes all four GLSL files. The
  `.gsh` is fixture text, not a CafeGLSL binary.
- Native Engine CTest passed 11/11 tests. No GX2 texture upload, authentic
  shader compilation/loading, rendered output, emulator, or hardware test was
  performed. The adapter remains experimental and does not add GX2 geometry
  to the generic capability query.

## Experimental PS3 RSX indexed color and texture slice (2026-12-15)

Extended the opt-in `Proteus::proteus-gfx-rsx` adapter and C ABI with indexed
clip-space RGBA8 vertex-color and textured meshes plus RGBA8 CPU texture upload.
The caller supplies a live PSL1GHT RSX context and bound render surface. The
adapter copies mesh/texture data into RSX-addressable allocations, pads texture
rows, converts RGBA bytes to A8R8G8B8 words, sets viewport/scissor/depth/alpha
state, binds a linear-filtered clamp-to-edge texture and submits indexed
triangles. Shader assets are built from checked-in `.vcg`/`.fcg` sources through
the selected PSL1GHT host `cgcomp` and `bin2s` programs; CMake assembles the
generated source with the selected PPU compiler. The [PSL1GHT README](https://github.com/ps3dev/PSL1GHT)
documents NVIDIA Cg Toolkit as a separately installed dependency for its
shader workflow. This workspace's installed `cgcomp` compiled these assets;
no toolkit acquisition or build was attempted.

- With PS3Dev PPU GCC 7.2.0, configured the Engine using
  `PROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON`,
  `PROTEUS_ENGINE_BUILD_RSX_RENDERER=ON`, and
  `PROTEUS_ENGINE_ENABLE_GLTF=OFF`. The glTF option was disabled because its
  pinned source was not present locally and network fetches were unavailable.
- Built the full configured Engine and `proteus_rsx_geometry_link_probe`.
  `cgcomp` emitted nonempty color shader binaries (160-byte `.vpo`, 80-byte
  `.fpo`) and textured shader binaries (192-byte `.vpo`, 128-byte `.fpo`).
  `bin2s` embedded them, PPU GCC assembled them, and the PS3 linker produced a
  statically linked 64-bit big-endian PowerPC ELF.
- Installed the Engine to a clean temporary PS3 workspace and configured and
  linked a separate `PROBE=rsx` consumer against the exported
  `Proteus::proteus-gfx-rsx` target. Its output is also a statically linked
  64-bit big-endian PowerPC ELF.
- The probe was not executed. No shader loading on hardware, RSX texture cache
  visibility, texture channel output, draw output, emulator run, package build,
  or physical PS3 test was performed. RSX resource lifetime, shader memory
  accounting, and global state restoration remain open.
- After a clean rebuild of the RSX target, the standalone target link probe
  passed. The remaining PS3 Engine targets, including SDL UI, completed after
  their longer GCC 7.2 compile; the updated Engine package installed to a clean
  temporary prefix. A separately configured consumer then linked against the
  exported `Proteus::proteus-gfx-rsx` target and installed archive.

## Native Vulkan 1.0 offscreen reference (2026-12-15)

Added optional host target `Proteus::proteus-gfx-vulkan`. It compiles checked-in
GLSL shaders to Vulkan 1.0 SPIR-V with the host `glslangValidator`, embeds
them into the library, and exposes a C API for indexed clip-space RGBA8
triangles, synchronous RGBA8 offscreen rendering, and pixel readback. The
renderer uses an explicit graphics queue, render pass, command buffer, and
fence; it does not create a surface or present to a window.

- Configured with Vulkan 1.3.275 headers/loader and glslangValidator, then
  built all Engine targets with `PROTEUS_ENGINE_ENABLE_VULKAN=ON`.
- CTest `gfx_vulkan_reference` passed on Mesa lavapipe (`llvmpipe`, LLVM
  20.1.2). It checked a rendered triangle pixel and an untouched clear pixel.
- Installed the Engine package to a clean temporary Linux prefix. A separately
  configured `PROBE=vulkan` consumer found the exported Vulkan dependency,
  compiled, and linked against `Proteus::proteus-gfx-vulkan`.
- This is host compile/link and software-renderer evidence only. No window
  presentation, texture sampling, depth testing, Android Vulkan profile,
  console build, emulator, or hardware test was performed. See
  [console rendering](console-rendering.md#optional-native-vulkan-offscreen-renderer)
  for commands and current API limits.

## Versioned portable graphics facade (2026-12-15)

Added `Proteus::proteus-gfx` and public C header `proteus/gfx.h`. Version 1
supports a borrowed SDL_Renderer profile and, when the optional native GL
renderer is built, an SDL window/OpenGL 3.3 profile. It reports dimensions,
backend identity, and supported/unsupported features. Both profiles provide
RGBA8 textures, clear, selectable source-alpha blending, indexed 2D/3D draws,
copied/updateable 2D/3D mesh resources with CPU byte accounting, and
presentation. Device teardown releases outstanding facade textures and
meshes. SDL uses painter sorting and reports depth testing unavailable;
OpenGL reports depth testing. SDL and OpenGL profiles report render-target
support, implemented with SDL target textures and GL framebuffers respectively;
OpenGL targets also carry depth storage. Both expose the target as a sampleable
RGBA8 texture after `end`. Neither
exposes programmable pipelines or a portable GPU-idle wait.

- Native Engine full build and CTest passed 12/12. The new software-renderer
  test checked reported capabilities, rejected a texture used with the wrong
  device, verified invalid-index rejection and transactional mesh updates,
  confirmed source-array edits do not alter copied mesh data, checked memory
  accounting, rendered 2D/3D mesh plus clear/color/texture/blend pixels, and
  confirmed idle-wait reports unsupported.
- With `PROTEUS_ENGINE_ENABLE_OPENGL=ON`, the full Engine build and CTest passed
  13/13. The OpenGL facade pixel test verified versioned capabilities, textured
  mesh output, 3D mesh updates, depth ordering, render-target clear, and
  subsequent sampling, including depth ordering inside a framebuffer target,
  through the unified API on Mesa's offscreen driver.
- With the SDL software renderer, the full Engine CTest passed 12/12; the
  facade test verifies target capability reporting and tests render-to-texture
  plus subsequent sampling when that renderer advertises target support.
- Installed the package to a clean Linux prefix; a separately configured
  `PROBE=facade` consumer compiled as C and linked against the exported target.
- Installed the OpenGL-enabled package to a separate prefix; the exported
  facade C consumer linked with the transitive `OpenGL::GL` dependency.
- Cross-built the SDL-only facade, installed it into isolated Proteus platform
  prefixes, then compiled and linked an independent C facade consumer for Wii
  and Wii U (devkitPPC GCC 16.2.0) and PS3 (PS3Dev PPU GCC 7.2.0). These were
  compile/link checks; no target binary was executed.
- Built and installed the full Engine package, then configured and linked an
  independent C-source consumer with the selected SDK toolchain on Wii
  (devkitPPC GCC 16.2.0, 32-bit big-endian PowerPC ELF), Wii U (devkitPPC GCC 16.2.0,
  32-bit big-endian PowerPC ELF), and PS3 (PS3Dev GCC 7.2.0, 64-bit
  big-endian PowerPC ELF). The facade is available because each package found
  its target SDL2 fork.
- Console consumers were not executed. This verifies configure/build/install
  and static link only; SDL port presentation, target pixels, timing, texture
  lifetime under real drivers, emulator behavior, and hardware output remain
  unverified. SDK CMake configs emitted existing warnings that shared SDL
  component targets are converted to static on these targets.

## GX2 and RSX owned render targets (2026-12-15)

Added backend-owned offscreen target resources alongside the portable facade.
The GX2 target allocates a tiled RGBA8 color surface, D24S8 depth surface and
the SDK-reported auxiliary storage; it exposes the color surface through a
borrowed `ProteusGfxGx2Texture` view. Begin binds and clears both buffers. End
waits for GX2 draws and invalidates color/texture caches before later sampling.
The RSX target allocates 64-byte-aligned local A8R8G8B8 and Z24S8 storage,
builds a `gcmSurface`, and exposes its color surface through a borrowed
`ProteusGfxRsxTexture` view. It binds the surface and sets viewport/scissor/depth
state; same-context command ordering and texture-cache invalidation are used
before later sampling, while caller code must keep allocations alive until GPU
reads complete. Both report allocation sizes and leave display-surface
selection with the caller.

- Reconfigured the Wii U Engine build with
  `PROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON` and
  `PROTEUS_ENGINE_BUILD_GX2_RENDERER=ON`, then built
  `proteus_gx2_geometry_link_probe`. WUT headers and libraries compiled and
  linked the new allocation, binding, sampling-view, and memory-query API with
  devkitPPC GCC 16.2.0.
- Reconfigured the PS3 Engine build with
  `PROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON` and
  `PROTEUS_ENGINE_BUILD_RSX_RENDERER=ON`, then built
  `proteus_rsx_geometry_link_probe`. Local `cgcomp` and `bin2s` compiled and
  embedded the color and textured shaders; PS3Dev PPU GCC 7.2.0 compiled and
  linked the owned target API into a 64-bit big-endian PowerPC ELF.
- Installed each Engine package into its isolated Wii U or PS3 test prefix,
  then separately configured `tests/console-render` with `PROBE=gx2` or
  `PROBE=rsx`. Both installed consumers compiled and linked against the
  exported `Proteus::proteus-gfx-gx2` or `Proteus::proteus-gfx-rsx` target.
- These are cross compile/link results only. Neither probe was executed. GX2
  shader loading, buffer state and target display are untested on Wii U;
  RSX surface binding, rendered pixels, texture-cache visibility, and queued
  resource retirement are untested on PS3. No emulator or hardware run was
  performed.

## GX2 immediate resource retirement (2026-12-19)

GX2 mesh, owned texture, and offscreen target destruction now call
`GX2DrawDone()` before releasing GPU-visible memory. The C API documents that
these destroy calls can block; a deferred-release queue remains future work.
This closes the immediate use-after-free window when a caller destroys a
resource after submitting draws without first ending a render-target pass.

- Rebuilt `proteus-gfx-gx2` in `build/engine/wiiu` with devkitPPC GCC 16.2.0.
- Rebuilt `proteus_gx2_geometry_link_probe`; the Wii U ELF linked successfully.
- This was compile/link verification only. No Wii U execution or display
  validation was performed. See the following entry for the separate RSX
  resource-retirement implementation and its compile/link evidence.

## RSX immediate resource retirement (2026-12-19)

The PS3 RSX adapter now remembers the owning command context for pipelines,
drawn meshes/textures, and offscreen targets. Destroying these resources calls
PSL1GHT `rsxFinish(context, ref)` before freeing RSX-visible storage. The
adapter rejects using one pipeline, mesh, texture, or target across multiple
contexts because a single fence would not prove completion for every command
stream. Resources that have not been submitted do not need a wait. The fence
implementation follows the PSL1GHT API, which appends a reference command,
flushes the buffer, and waits for the reference value to complete
([PSL1GHT `buffer_impl.h`](https://github.com/ps3dev/PSL1GHT/blob/master/ppu/librsx/buffer_impl.h)).

- Rebuilt `proteus-gfx-rsx` and `proteus_rsx_geometry_link_probe` with the
  installed PS3Dev PPU GCC/G++ 7.2.0 toolchain.
- Installed the Engine into the isolated PS3 workspace and separately
  configured and linked `tests/console-render` with `PROBE=rsx`.
- Inspected the independent consumer as a 64-bit big-endian PowerPC ELF.
- No PS3 binary was executed. Fence timing, concurrent command contexts,
  rendered output, and physical-device behavior remain unverified.

## GX2 and RSX resource budgets (2026-12-19)

Added a shared thread-safe byte-budget tracker and backend C APIs to set a
limit (`0` means unlimited) and query configured, current, and peak tracked
bytes. The trackers account for GX2R mesh allocations, RGBA8 texture surfaces,
and color/depth render targets; the RSX tracker accounts for mesh payloads,
aligned RGBA8 image payloads, and color/depth surfaces. Excluded: shader code,
display buffers, SDK/runtime allocations, allocator metadata/alignment waste,
and temporary GX2R mesh alignment overhead before the SDK reports its exact
size. GX2 target allocations are sized and checked before memory allocation.
Thus this limits resources retained by these APIs; it is not a total GPU or
system-memory cap. Budgets are capped at 4 GiB because the shared counter uses
32-bit bytes, and setting a limit below current tracked use is rejected.

- Linux `gfx_memory_budget` CTest passed single-thread accounting, limit
  rejection, release/peak behavior, and concurrent reservations.
- Wii U `proteus-gfx-gx2` and the independent installed `PROBE=gx2` C/C++
  consumer compiled/linked with devkitPPC GCC 16.2.0; artifact is 32-bit
  big-endian PowerPC ELF.
- PS3 `proteus-gfx-rsx` and the independent installed `PROBE=rsx` C/C++
  consumer compiled/linked with PPU GCC 7.2.0; artifact is 64-bit big-endian
  PowerPC ELF.
- No target resource allocation or budget rejection was executed on hardware.

The standalone native Engine build's complete CTest suite also passed after
the GX2/RSX changes: `ctest --test-dir build/engine/linux
--output-on-failure` reported 26/26 tests passing. The Linux, Wii U, and PS3
Engine build directories were up to date when rebuilt with `cmake --build
build/engine/<platform> --parallel 2`; target profiles remain compile/link
only, with no console binaries executed.

## GX2 shader source validation (2026-12-19)

Added a host test that checks the six GX2 GLSL stage sources against the
renderer ABI: `aPosition`, `aColor`, `aUv`, `uTexture`, `ProteusTransforms`,
and the varying locations/types consumed by each pair. When
`glslangValidator` is present, CTest syntax-checks all six stages and links the
four color, textured, MVP-color, and MVP-textured stage pairs. The local suite
passed all twelve GX2 state, source-contract, syntax, and stage-link checks,
and the complete Engine CTest suite passed 37/37.

These use glslang's OpenGL SPIR-V profile to validate GLSL syntax and matching
interfaces. They do not validate CafeGLSL extensions, GFD packaging, GX2
shader binary loading, or Wii U output. CafeGLSL remains absent from the
installed SDK and host PATH.

## GX2 clear-color parity with RSX (2026-12-20)

- Made Wii U display and offscreen render-target begin calls share one
  validator/normalizer: null or non-finite RGBA input is rejected, and finite
  channels are clamped to `[0,1]`, consistent with the RSX clear contract.
- The native `gx2_display_target_state` CTest passed (1/1), covering lower and
  upper clamping, in-range preservation, null pointers, and NaN rejection.
- Rebuilt `proteus-gfx-gx2` and `proteus_gx2_geometry_link_probe.elf` with the
  local Wii U SDK profile. This is compile/link evidence; no Wii U display or
  render-target pixels were observed.

## RSX render-target clear pass (2026-12-15)

Added `proteus_gfx_rsx_render_target_begin_clear()` so a reused offscreen
target can begin with a caller-selected finite RGBA color and far-depth/stencil
clear. It clamps and packs RGBA into the PS3 A8R8G8B8 clear word, binds the
target surface, and sets viewport/depth state before issuing the clear. The
existing begin call remains available when callers need to preserve contents.
The color packing helper is shared with the native RSX clear adapter and has a
host unit test for rounding, clamping, and channel order.

- The native Engine CTest suite passed 20/20. `rsx_color_packing` covers color
  byte packing; `rsx_mvp_validation` checks a finite identity matrix and rejects
  null, NaN, and infinite values.
- PS3Dev PPU GCC/G++ 7.2.0 rebuilt the RSX renderer and its link probe, and
  the installed `Proteus::proteus-gfx-rsx` consumer linked with the new symbol.
- No PS3 binary execution, rendered-pixel, emulator, or hardware test was run.

## PS3 RSX MVP mesh shaders (2026-12-15)

Added embedded Cg vertex shader pairs for colored and textured object-space
meshes. Both multiply position by a caller-supplied column-major 4x4 MVP matrix;
the existing clip-space entry points remain available. The renderer resolves
the shader's `uMvp` constant at pipeline creation and rejects null or non-finite
matrices before issuing draw commands. Cg's `mul(matrix, vector)` operation is
used for this column-vector convention, as described in the
[NVIDIA Cg User's Manual](https://download.nvidia.com/developer/cg/Cg_Users_Manual.pdf).
`cgcomp` generated both authentic `.vpo` programs, and `bin2s` embeds them with
the existing shader assets.

- PSL1GHT `cgcomp` compiled `mvp_color.vcg` and `mvp_textured.vcg`; the
  compiled program metadata contains `uMvp`.
- PS3Dev PPU GCC/G++ 7.2.0 rebuilt the renderer and link probe. The installed
  `Proteus::proteus-gfx-rsx` consumer also linked both new MVP APIs.
- Shader transform convention is documented as column-major input multiplied
  by a column vector. No RSX execution, emulator image, or hardware rendering
  test has verified the projected output.

## SDL2 controller motion events (2026-12-15)

Added accelerometer and gyroscope event kinds for SDL2 2.0.14 or newer. The
bridge preserves the v1 `ProteusInputEvent` layout and adds the timestamp to
`ProteusInputEventV2` through `proteus_sdl2_poll_event_v2`. Sensor events carry
the session-local controller ID and x/y/z sample in `x`, `y`, and `value`.
Acceleration is expressed in m/s^2 and angular velocity in radians/second,
following SDL's controller sensor units.

- Configured the native Engine with its fetched SDL2 dependencies and
  `PROTEUS_ENGINE_BUILD_SDL2_TESTS=ON`, then built
  `proteus_input_sdl2_test` with GCC 13.3.0.
- `ctest --test-dir build/input-sensor-linux -R input_sdl2_c_abi
  --output-on-failure` passed 1/1. The test pushed a synthetic acceleration
  event through SDL and checked its event kind, device ID, axis values, and
  nonzero SDL timestamp. Gyroscope mapping compiles but was not driven by a
  physical sensor.
- No physical controller sensors, SDL console ports, calibration, or native
  Wii/Wii U/PS3 sensor adapters were tested or implemented.
- Rebuilt `proteus-sdl2` with the versioned input API for Wii using devkitPPC
  GCC 16.2.0, Wii U using devkitPPC GCC 16.2.0, and PS3 using PPU GCC 7.2.0.
  These verify compilation against each installed SDL2 fork only; sensor event
  delivery on those ports was not tested.
- Exposed SDL mapping-string insertion and mapping-file loading. The same host
  CTest attaches a virtual joystick, adds a mapping from its runtime GUID, and
  verifies SDL recognizes it as a GameController. Wii, Wii U, and PS3 SDL2
  bridge targets recompiled successfully after adding these APIs; no physical
  controller mapping was tested there.
- Added controller open/close, instance-ID, sensor-capability, and sensor
  enable APIs. The Linux virtual-device test verifies its mapped handle returns
  the expected instance ID and that the absent accelerometer is reported as
  unsupported. The same bridge target compiles for Wii, Wii U, and PS3; this is
  not evidence of controller enumeration or sensor support on console.
- Added basic controller rumble capability and output calls. The Linux virtual
  controller reports rumble as unsupported, and CTest confirms the bridge
  returns its explicit unsupported status. The API compiles for Wii, Wii U,
  and PS3, but no target rumble behavior was tested.

## Backend-independent input action maps (2026-12-15)

Added the independently installable `Proteus::proteus-input` library with a
bounded, allocation-free C evaluator for ordered action bindings. It supports
exact event type, device/control wildcards, exact modifier chords, button
press/release values, and normalized axis dead zones with rescaling, inversion,
and a bounded multiplier. Malformed bindings and normalized axis values outside
`[-1, 1]` are rejected. SceneTree integrates mapped navigation/accept actions;
binding persistence and Editor controls remain future work.

- Reconfigured the host Engine offline and built `proteus_input_action_map_test`
  and `proteus_input_action_map_c_test`; CTest passed both C++ behavior tests
  and a C-source ABI consumer.
- Built the full native Engine configuration and passed CTest 15/15. Installed
  it to `build/input-action-install`; separately configured and ran
  `tests/console-render` with `PROBE=input`, which linked the installed
  `Proteus::proteus-input` target and evaluated a keyboard binding.
- Cross-built `proteus-input` as a static library with devkitPPC GCC 16.2.0 for
  Wii and Wii U and PS3Dev PPU GCC 7.2.0 for PS3. No target binary was run.
- Host `scene_input_dispatch` tests remapped down and accept behavior. The
  `proteus-scene` library, including its new input dependency, builds for Wii,
  Wii U, and PS3; those are compile checks only.

## Android NDK motion-sensor adapter (2026-12-15)

Added the optional `Proteus::proteus-input-android` target and C API in
`proteus/input_android.h`. The adapter attaches to an application-owned
`ALooper`, reports accelerometer/gyroscope availability, registers a requested
sampling interval, and reads bounded sample batches. Nonzero batching latency
is explicitly unsupported at the current Android API floor. Samples
preserve the NDK sensor handle and nanosecond timestamp; acceleration is in
m/s^2 and angular velocity in radians/second. Android's sensor clock is kept
separate from `ProteusInputEventV2.timestamp_ms`.

- Reconfigured the existing Android arm64-v8a NDK r25b Engine build with
  `-DPROTEUS_ENGINE_BUILD_ANDROID_INPUT=ON` and built
  `proteus-input-android`; NDK Clang compiled both the adapter and its
  dependency, then linked both static archives.
- Compiled a C-language API consumer and linked it into an arm64-v8a Android
  executable against the installed NDK API 24 stubs and the NDK `libandroid` link stub.
- Sensor delivery, looper integration in an application, device orientation
  transforms, background lifecycle, emulator behavior, and APK packaging are
  unverified. This is compile/link evidence only.

## Wii U VPAD GamePad input adapter (2026-12-15)

Added optional `Proteus::proteus-input-wiiu` and public C API
`proteus/input_wiiu.h`. CMake enables it by default only when configuring the
Wii U profile with the WUT VPAD header found; it remains absent from host and
other console builds. The adapter samples channel 0 button state/edges, sticks,
calibrated 854x480 touch, accelerometer (g to m/s^2), gyro (degrees/second to
radians/second), battery code and headphone state. It exposes binary rumble
duration up to one second at WUT's 120 Hz resolution.

- Configured a fresh Wii U build using `/opt/devkitpro/cmake/WiiU.cmake`,
  devkitPPC GCC/G++ 16.2.0, `/opt/devkitpro/wut/include`, and the SDK `wut`
  library. Built `proteus-input-wiiu` and linked
  `proteus_wiiu_input_link_probe` as a PowerPC target executable.
- Repeated configuration without setting the adapter option; WUT header
  detection enabled the target by default, and the C-source link probe passed
  again.
- This verifies compilation and link resolution against installed WUT only.
  The probe was not run. No GamePad, touch coordinate orientation, calibration,
  sensor output, rumble, battery code interpretation, DRC audio, KPAD/Wiimote,
  packaging, or hardware behavior was tested.

## PS3 cellPad input adapter (2026-12-15)

Added optional `Proteus::proteus-input-ps3` with C ABI
`proteus/input_ps3.h`. CMake enables it by default when the PS3 profile finds
PSL1GHT `io/pad.h`; it is absent from other targets. The adapter reads a
specified controller port and maps digital controls, normalizes analog sticks
with Y positive upward, preserves pressure and SIXAXIS fields as raw values,
reports pressure/sensor/rumble capability bits, toggles pressure/sensor modes,
and drives the small and large rumble motors only when supported.

- Configured a fresh PS3 build through `cmake/toolchains/Proteus.cmake` using
  `/home/topher/bin/ps3dev/ps3.toolchain.cmake`, PPU GCC/G++ 7.2.0, and
  `/home/topher/bin/ps3dev/ppu/lib/libio.a`. The SDK header detection enabled
  the option by default; `proteus-input-ps3` compiled and the C-source
  `proteus_ps3_input_link_probe` linked successfully.
- This is compile/link evidence only. The probe was not run; no controller,
  pressure mode, SIXAXIS calibration/units, rumble behavior, hot-plug, or
  hardware path was tested.

## GameCube PAD and Wii PAD/WPAD adapters (2026-12-15)

Added libogc C APIs in `proteus/input_libogc.h`. The GameCube/Wii PAD adapter
scans four wired controller channels and returns button edges, normalized
sticks, trigger values, and motor control. Wii additionally builds the WPAD
adapter for four remote channels, maps remote/Classic/Nunchuk button masks,
uses libogc's calibrated expansion stick ranges, and exposes extension axes,
Classic shoulder values, gravity/orientation values, IR validity/coordinates,
expansion type, battery code, and rumble. WPAD format selection is explicit;
applications initialize libogc.

- Fresh Wii build with devkitPPC GCC/G++ 16.2.0 autodetected both libogc
  headers and built `proteus-input-pad` and `proteus-input-wpad`; both C-source
  link probes produced PowerPC ELFs.
- Fresh GameCube build autodetected `ogc/pad.h` and built
  `proteus-input-pad`; the C-source link probe produced a PowerPC ELF.
- These are compile/link checks only. Probes were not run; no pairing, actual
  pad state, analog calibration, WPAD sensor units, IR setup, rumble, speaker,
  battery interpretation, emulator, or hardware behavior was verified.

## Fixed-function GX 3D colored geometry (2026-12-15)

Extended the opt-in libogc GX geometry adapter with indexed colored 3D
triangles. It accepts caller-provided row-major libogc `Mtx` (3x4 position)
and `Mtx44` (4x4 perspective) matrices, configures a GX perspective projection,
and enables depth compare/write. It requires the application to configure an
EFB depth buffer and clobbers documented GX state. UVs are ignored; there is
no texture/material path in this API.

- Fresh GameCube and Wii CMake builds enabled native clear plus
  `PROTEUS_ENGINE_BUILD_GX_3D=ON`. devkitPPC GCC/G++ 16.2.0 compiled
  `gx_renderer.cpp` and linked the C-source `proteus_gx_3d_link_probe` to
  PowerPC ELFs on both targets.
- The probes were not run. Matrix convention at runtime, depth-buffer setup,
  clipping, raster output, state restoration, and hardware rendering remain
  unverified.

## GX RGBA8 textures and textured 3D draws (2026-12-15)

Added owned RGBA8 texture resources for the libogc GX adapter. Creation converts
row-major RGBA pixels (including caller-specified row pitch) into GX's 4x4
tiled, two-plane RGBA8 storage, repeats edge texels for partial tiles, allocates
32-byte-aligned memory, flushes the CPU data cache, and initializes clamp
sampling with nearest or linear filtering. Memory usage is queryable; destruction
waits for queued GX draws before freeing storage. The indexed 3D draw path binds
the texture and modulates it by vertex color. It continues to require caller
matrix and EFB depth setup and clobbers GX state.

- Added host CTest `gx_rgba8_texture_tiling` for 1x1 and non-tile-aligned,
  row-pitched images, edge padding, channel planes, and invalid pitch/dimensions;
  it passed in `build/resume-engine`.
- Rebuilt `proteus_gx_3d_link_probe` for GameCube and Wii with
  `PROTEUS_ENGINE_BUILD_GX_3D=ON`. devkitPPC GCC/G++ 16.2.0 compiled the tiler
  integration and linked both PowerPC ELFs.
- The link probes were not executed. GX texture byte order as sampled by the
  GPU, filtering, depth setup, matrix behavior, cache visibility during actual
  rendering, and hardware pixels remain unverified. No target runtime or
  hardware render was tested.

## GX textured 2D triangles and alpha blending (2026-12-15)

Added a fixed-function GX 2D draw call that samples the owned RGBA8 textures,
modulates by per-vertex color, and uses source-alpha blending over the existing
EFB color. It uses normalized UVs and an orthographic pixel projection; the
caller remains responsible for GX initialization, frame lifecycle and restoring
state.

- Enabled `PROTEUS_ENGINE_BUILD_GX_2D=ON` in the GameCube and Wii GX builds and
  linked `proteus_gx_geometry_link_probe` against libogc on both with devkitPPC
  GCC/G++ 16.2.0. The probe now references texture create, textured draw and
  destroy APIs.
- These probes were not executed. Blending math, sampled pixels, EFB setup,
  state restoration, and hardware output remain unverified.

## Wii U GX2 TV and GamePad display passes (2026-12-15)

Added a GX2 display-pass API over WUT WHBGfx's TV and DRC render contexts. It
queries each SDK-owned color surface's dimensions, starts one WHBGfx frame,
selects the corresponding display context, binds and clears its color/depth
buffers, copies each completed pass to its matching scan buffer, and finishes
the frame after the caller has rendered the desired outputs. The app remains
responsible for WHBGfx and ProcUI initialization/lifecycle, scene selection,
input routing and audio routing. The new API is not yet connected to
`WiiUGamePadViewport` scene traversal.

The GX2 adapter now rejects overlapping offscreen render-target and WHBGfx
display passes before changing global render bindings. The APIs do not yet save
and restore nested color/depth state, so an offscreen pass must complete before
`wiiu_begin_frame`; callers can then sample its texture in TV/GamePad passes.
Textured GX2 draws also reject sampling the texture view of the currently bound
offscreen target, preventing a read/write feedback loop while allowing a
different completed target to be sampled.

- Configured a fresh Wii U build with `PROTEUS_ENGINE_BUILD_GX2_RENDERER=ON`,
  `PROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON`, and `PROTEUS_ENGINE_ENABLE_GLTF=OFF`
  (the default glTF FetchContent source was unavailable without network access).
  devkitPPC GCC/G++ 16.2.0 compiled and linked
  `proteus_gx2_geometry_link_probe.elf`, which references the display size,
  frame and pass APIs.
- Rebuilt and installed the Engine with the transition guards, then configured
  and linked `tests/console-render` as an independent Wii U C/C++ consumer. Its
  probe references the public render-target and display APIs from both
  languages; both outputs are 32-bit big-endian PowerPC ELF executables.
- The shared GX2 state test covers permitted target-to-display sequencing,
  rejection of overlapping pass states, active-target feedback rejection, and
  sampling a separate target view. `ctest --test-dir build/engine-native -R
  gx2_display_target_state --output-on-failure` passed.
- No target or emulator execution was performed. TV/DRC scanout, frame pacing,
  ProcUI suspension/reacquisition, and rendering pixels remain unverified.

## Wii U GamePad scene subtree and input routing (2026-12-15)

The bounded scene loader now instantiates `WiiUGamePadViewport`, including as a
scene root. SceneTree can dispatch pointer, touch, keyboard/controller actions,
and mapped actions to the primary or GamePad subtree separately; each display
maintains its own button-focus index. The SDL2 UI renderer has
`draw_display()` for primary output or GamePad subtree preview. This is scene
selection/input isolation and a host preview path, not a native Wii U GX2 UI
renderer or automatic VPAD event bridge.

- The rebuilt host Engine passed all 17 tests in
  `ctest --test-dir build/resume-engine --output-on-failure`, including JSON
  loading, separate focus/action/pointer dispatch, and `scene_display_ui_routing`
  software-renderer pixel checks proving each display omits the other subtree.
- With the Wii U Proteus toolchain and WUT, `proteus-scene-json` and
  `proteus-ui-sdl2` compiled as target libraries using devkitPPC GCC/G++ 16.2.0.
- No Wii U binary was run. VPAD event integration, native GX2 scene drawing,
  DRC scanout, audio routing, ProcUI lifecycle transitions, and hardware output
  remain unverified.

## VPAD sample to SceneTree input router (2026-12-15)

Added `WiiUSceneInputRouter` as a portable C++ layer over the existing
`ProteusWiiUInputState` sample. A/B and D-pad presses map to accept/cancel and
navigation by default; matched user action bindings override those defaults.
Callers choose a display target for button events, while calibrated touchscreen
down events default to `WiiUGamePadViewport`. The router rejects invalid touch
coordinates, emits only one down per continuous contact, and re-arms on release.
It consumes sampled data and does not call WUT or poll hardware itself.

- CTest `wiiu_scene_input_routing` passed using synthetic samples for default
  actions, per-display buttons, custom mapping, calibrated touch, duplicate
  contact suppression, invalid coordinates, and contact re-arming.
- `proteus-scene` compiled with the router for Wii U using devkitPPC 16.2.0,
  Wii using devkitPPC 16.2.0, and PS3 using PPU GCC 7.2.0. The PS3 configure
  explicitly disabled scene JSON because JsonCpp is not provided by that SDK
  configuration; the scene/input library itself compiled.
- No physical VPAD test was run. Stick-axis navigation, input event timing,
  hardware touch calibration and GamePad audio are not established by these
  results.

## Proteus Editor scene undo and redo (2026-12-15)

Added a bounded snapshot history for the host scene document. Scene edits are
recorded as completed ImGui interactions, so typing into one active property
field coalesces into a single undo step. The Editor exposes Scene → Undo/Redo
and Ctrl+Z/Ctrl+Y, excluding text-entry focus so input widgets retain their
own undo behavior. Undo/redo recomputes the unsaved marker against the last
saved scene; recording a new edit after undo discards the redo branch.

- `project_manifest_test` covers snapshot equality, undo, redo, unchanged
  snapshots, and redo-branch invalidation.
- The `proteus-gui` target rebuilt successfully and the `project_manifest`
  CTest passed with the history cases. Interactive shortcut/focus behavior
  remains to be verified. History is currently in-memory only; it does not
  recover edits after a crash or project reload.
- The full Workbench/Engine integration suite in `build/proteus-gui` passed
  15/15 tests, including the Engine native build and Engine CTest integration.

## Proteus Editor scene hierarchy operations (2026-12-15)

Added Scene Inspector actions to move a selected node up/down among siblings,
indent it under its previous sibling, or outdent it to immediately after its
parent. Root movement and operations without a valid sibling/parent are
rejected. The shared host operation updates the selected index path to keep
pointing at the moved node, and GUI mutations are recorded by the scene undo
history.

- `project_manifest_test` covers sibling reorder, indent/outdent structure and
  updated selection paths, plus root rejection.
- The GUI was rebuilt and the full Workbench/Engine CTest suite passed 15/15.
  Drag-and-drop reparenting, stable node IDs, interactive layout behavior, and
  crash recovery remain open.

## Proteus scene node UUID identities (2026-12-15)

Schema-v1 scene nodes now have an optional UUID `id` field. The manager assigns
IDs to new/default scenes, preserves them during reorder/reparent, and adds
missing IDs when loading older files; these files show as unsaved until saved
back with the IDs. Duplicate or malformed IDs are rejected. The Engine's
runtime loader accepts legacy nodes without IDs and preserves present IDs in
`Node::editor_id` without treating them as user properties.

- `project_manifest_test` verifies initialized scene IDs, unique IDs across a
  tree, save/reload stability, automatic ID migration, and duplicate rejection.
- `scene_json_runtime_load` verifies runtime ID preservation, duplicate and
  malformed ID rejection, and legacy-file compatibility. Both focused tests
  passed; `python3 -m json.tool schemas/proteus.scene.schema.json` succeeded.
- Editor GUI rebuilt successfully. UUID editing and interactive selection
  persistence were not manually exercised; IDs are ready for those follow-up
  features, but current selection tracking still uses scene index paths.
- Fresh Proteus toolchain builds of the `proteus-scene-json` target succeeded
  for Wii, Wii U, and PS3. Wii/Wii U used the installed devkitPPC GCC/G++
  16.2.0 toolchain; PS3 used the installed PS3Dev PPU GCC/G++ 7.2.0 toolchain
  with the pinned JsonCpp source. Each produced a static archive. This confirms
  compilation and archive linking for the scene JSON module only; it does not
  validate a full game executable, graphics/audio runtime, emulator, or
  hardware. A prior attempt to reuse a stale Wii build directory was correctly
  rejected by the toolchain fingerprint check, so each result used a fresh
  build directory.

## Runtime node lookup by Editor UUID

`Node::find_by_editor_id()` now resolves a loaded scene node or any descendant
by its stable UUID, with const and mutable overloads. Empty and unknown IDs
return null. The runtime JSON test covers root and nested lookup, const access,
and misses. `scene_json_runtime_load` passes on the native host, and the
`proteus-scene` library rebuilt for Wii, Wii U, and PS3. This enables callers
to retain node references across hierarchy reorderings; it does not yet make
Editor selection persist across reloads or add mutation-safe handles.

## Wii U GamePad audio route investigation (2026-12-15)

The installed devkitPro WUT headers expose `AXSetVoiceDeviceMix` and device
types for TV and DRC, so native per-voice routing is available below SDL2.
However, the installed SDL2 port provides headers and libraries without its
Wii U backend source, and WUT leaves device channel indexing undocumented.
An SDL Wii U audio patch found during research configures separate TV/DRC mix
arrays, but it is not an authoritative description of the current port. The
Proteus SDL audio helper therefore continues to reject non-main output routes
instead of silently routing GamePad audio to TV or assuming channel semantics.

- No Proteus AX voice adapter or GamePad speaker output is implemented.
- No Wii U audio link/runtime or physical speaker test was run.
- Next step: validate device mix layout against the exact SDL/WUT backend
  revision, then add a native WAV playback adapter and link/runtime probe.

## Runtime Node3D scene transforms (2026-12-15)

- The Engine scene loader now instantiates `Node3D`, `MeshInstance3D`,
  `Camera3D`, and `DirectionalLight3D`. Position, scale, and quaternion
  rotation are composed into `Transform3D`; mesh paths resolve beneath the
  project resource root and reject traversal.
- `scene_json_runtime_load` passed with a rotated, non-uniformly scaled node
  and a project-relative mesh reference. Full Engine CTest passed 21/21.
- `proteus-gui` rebuilt with the 3D Inspector controls, and
  `project_manifest` passed. Wii Engine libraries rebuilt with devkitPPC 16.2.
  This validates parser behavior and compilation only; scene-node rendering
  and interactive Editor input remain open.
- Nested `Node3D` transforms now compose local position/rotation/scale through
  intervening generic `Node` parents. The runtime parser test checks a
  translated, rotated, scaled hierarchy and verifies that detaching a node
  drops its former ancestor transform.

## Scene glTF renderer module (2026-12-15)

- Added `Proteus::proteus-scene-gltf`, which imports and caches glTF models,
  creates indexed Proteus graphics meshes and external base-color textures,
  and draws visible `MeshInstance3D` descendants with composed glTF and scene
  transforms. It requires an explicit caller-provided view-projection matrix.
- Native `scene_gltf_render` passed with the bundled model and mascot texture
  on an SDL software renderer; pixel readback confirmed raster output. Full
  Engine CTest passed 22/22 with cgltf 1.15 supplied from
  `/tmp/proteus-cgltf-src`.
- Installed the Engine to `/tmp/proteus-scene-gltf-install`; an independent
  CMake consumer found `ProteusEngine`, included the public renderer header,
  linked `Proteus::proteus-scene-gltf`, and built successfully.
- Configured and built `templates/proteus-game-testbed` as an independent
  consumer of that install, then ran its menu for three frames with SDL's
  dummy video/audio drivers. The scene and WAV startup paths completed without
  errors; this smoke run does not verify visible output on a display.
- `proteus-scene-gltf` compiled for Wii, Wii U, and PS3 using the installed
  SDK toolchains. The PS3 compile first exposed missing `std::lround` and
  `std::to_string` support in its libstdc++; the renderer now uses portable
  scalar rounding and generic diagnostics, and the PS3 compile then passed.
  These are module compile results; no console application link or runtime was
  performed. SDL 3D remains painter-sorted and has no depth buffer.
- Added `scene_gltf_depth`, an offscreen OpenGL regression test that compares
  a front-only render with far/near/far overlapping glTF instances and confirms
  identical pixels. This proves depth occlusion for the OpenGL scene path; it
  does not add depth to SDL or establish console display behavior.
- Rebuilt `proteus-scene-gltf` with the installed Wii devkitPPC, Wii U devkitPPC,
  and PS3 PPU toolchains after the facade documentation/header update. All three
  module builds passed; CMake reported expected SDK package deprecation and
  static-library conversion warnings. No console consumer link or runtime was
  performed by these commands.

## Android NDK dispatcher and APK prerequisites (2026-12-15)

- With `ANDROID_NDK_ROOT=/home/topher/bin/android-ndk-r25b` (NDK 25.1.8937393),
  configured a minimal CMake project using the public
  `cmake/toolchains/Proteus.cmake`, `PROTEUS_PLATFORM=android`,
  `ANDROID_ABI=arm64-v8a`, `ANDROID_PLATFORM=android-24`, and an explicit
  writable `PROTEUS_WORKSPACE=/tmp/proteus-android-workspace`. The dispatcher
  selected the NDK's `build/cmake/android.toolchain.cmake`; C++17 compile and
  executable link passed. `file` identified the output as an AArch64 Android
  PIE ELF with `/system/bin/linker64`. The target executable was not run.
- The first probe using the default `~/.local/proteus` overlay could not create
  that prefix because the current execution environment mounts it read-only;
  using a temporary Proteus workspace allowed the cross-build to proceed.
- APK packaging remains unverified. The local SDK only has Android platforms
  19 and 30–33, while the template requests platform 35; `gradle` is absent
  from PATH; no SDL2 `android-project` containing `SDLActivity.java` or
  matching Android Engine prefix was found. The template's API-35 APK command
  therefore cannot be exercised in this environment without those components.

## File-based scene resource roots (2026-12-15)

- `load_scene_json_file` now resolves relative media under the scene file's
  parent directory when the caller omits a resource root. An explicit project
  root still takes precedence. The host `scene_json_runtime_load` test covers
  both paths; the JSON-string loader retains its explicit-root semantics. The
  complete host Engine CTest suite passed 23/23 after this change.
- The modified runtime loader compiled as `proteus-scene-json` for Wii and Wii
  U with devkitPPC, and for PS3 with PPU GCC 7.2.0. These are module compile
  results; the cross builds did not run the host parser test or link a game.

## Workbench scene recovery snapshots (2026-12-15)

- Added stable workspace-local recovery paths keyed by the normalized project
  path and scene path; recovery data stays outside the project tree. The shared
  manager service atomically saves validated schema-v1 snapshots, loads them
  for recovery, and clears them after save/discard. Tests cover path isolation,
  round-trip, and clearing an absent or existing snapshot.
- The GUI saves dirty state on edits with a 500 ms maximum interval, writes a
  final snapshot at orderly shutdown, and offers restore/discard after opening
  a project. The `proteus-gui` target rebuilt and `project_manifest` passed.
  Interactive restore/discard and process-kill recovery still need manual GUI
  validation; snapshots use the existing atomic scene-file replacement path.

## Camera-driven glTF scene rendering (2026-12-15)

- Runtime scene JSON now instantiates and validates `Camera3D` field of view,
  near/far planes, and local transform. The Editor Inspector exposes those
  perspective values. `SceneGltfRenderer::draw(root, error)` selects the first
  visible camera, composes its global transform, derives a right-handed
  perspective matrix from the graphics output dimensions, and reports absent,
  singular, or invalid cameras.
- `scene_json_runtime_load` verifies camera values and rejects an invalid FOV.
  `scene_gltf_render` checks missing-camera diagnostics and uses a perspective
  camera to rasterize the bundled textured model on SDL software rendering.
  The OpenGL depth regression remains covered by `scene_gltf_depth`.
- Rebuilt and installed the Engine package, configured and linked the bundled
  testbed as an independent consumer, and ran its menu for three frames using
  SDL dummy video/audio drivers. Scene load, camera-driven draw submission,
  and WAV startup completed; dummy output does not establish visible display
  output. The Editor GUI also rebuilt with camera projection fields in its
  Inspector.
- Rebuilt `proteus-scene-gltf` and `proteus-scene-json` for Wii, Wii U, and
  PS3. All six module targets compiled. The independently configured bundled
  testbed also linked for Wii and Wii U. PS3 testbed linking is still in
  progress and has not been counted as a pass. No console binary was run;
  emulator and hardware output remain unverified. Full native Engine CTest
  passed 23/23.

## SDL scene depth fallback (2026-12-15)

- Profiles without `PROTEUS_GFX_CAP_DEPTH_TEST` now collect visible glTF mesh
  instances and submit them in descending clip-space depth (far-to-near),
  rather than relying on scene-tree order. Depth-tested profiles keep their
  existing submission path.
- Rebuilt `proteus_scene_gltf_renderer_test`; `scene_gltf_render` and
  `scene_gltf_depth` passed 2/2. The SDL pixel regression compares a near-only
  blue mesh against the same near mesh layered over a farther red mesh, proving
  the nearer opaque instance wins independent of tree order. The fallback is
  an approximate painter solution; intersecting geometry and transparent
  sorting still need depth buffers or a more detailed ordering model.

## SDL homogeneous 3D clipping (2026-12-15)

- SDL 3D submission now clips each indexed triangle in homogeneous coordinates
  against left, right, top, bottom, near, far, and a small positive-W plane.
  UVs and vertex colors are interpolated at clip intersections, then clipped
  polygons are fan-triangulated and depth-sorted for painter submission.
- Rebuilt `proteus_gfx_sdl2_test`; `gfx_sdl2_geometry` passed. Pixel assertions
  verify a triangle crossing the near plane remains visible and a triangle
  wholly behind it draws no pixels. Console compile/link and target rendering
  results: `proteus-gfx-sdl2` compiled for Wii, Wii U, and PS3 in the existing
  SDK build trees. These are static-library compile checks; no console sample
  was linked or run for this change.

## Orthographic Camera3D projection (2026-12-15)

- Runtime `Camera3D` now selects perspective (default) or orthographic
  projection. Orthographic cameras use a validated positive vertical
  `orthographic_size`; JSON loading rejects unknown modes and invalid sizes.
  The Editor Inspector shows a projection selector and the matching projection
  size control.
- Rebuilt the scene loader and renderer tests. `scene_json_runtime_load`,
  `scene_gltf_render` (including an orthographic software-raster image check),
  and `scene_gltf_depth` passed 3/3; the full Engine suite passed 23/23. The
  `proteus-gui` target rebuilt successfully. Console camera rendering remains
  compile-only and unverified at runtime.

## Directional glTF lighting (2026-12-15)

- The static glTF renderer now gathers visible directional lights, uses the
  world-space direction opposite their local -Z ray direction, and applies
  Lambert diffuse color with a 0.12 ambient floor to CPU mesh vertices. Missing normals are generated from
  indexed triangles. Runtime scene JSON and the Inspector expose light color
  and non-negative energy. This remains a simple compatibility lighting model,
  not glTF PBR.
- The renderer pixel test verifies a reversed directional light changes the
  rendered textured mesh and that hiding the light restores unlit vertex
  colors; the JSON test verifies color/energy and rejects negative energy.
- Native scene tests passed 2/2, the full Engine suite passed 23/23, and the
  `proteus-gui` target rebuilt with light controls. `proteus-scene-gltf`
  compiled for Wii, Wii U, and PS3. These are module compile checks; console
  application links and runtime lighting remain unverified.

## Embedded glTF base-color images (2026-12-15)

- The importer accepts a base-color image as an external URI, a `data:` URI
  with an explicit MIME type and base64 payload, or a glTF buffer view with a
  MIME type. Embedded payloads are rejected above 32 MiB. The SDL2_image
  loader decodes those bytes from memory. Image dimensions that overflow the
  pixel allocation are rejected.
- `scene_gltf_render` covers both a `data:` PNG and a buffer-view PNG on the
  software renderer. Configured `build/gltf-images` with
  `-DPROTEUS_ENGINE_ENABLE_GLTF=ON` and the fetched host prefix. The full
  Engine suite passed 23/23, including `scene_gltf_render`, `scene_gltf_depth`,
  and `scene_json_runtime_load`. This is a Linux software-renderer result.
  Console compile/link and on-hardware rendering were not rerun for this change.
  The Editor viewport is still a project-status panel, not a live scene view.

## Engine preset, SDL port, and renderer audit (2026-12-18)

- Added `engine/CMakePresets.json` for every registered toolchain profile.
  The presets are source-local to `engine/`, identify `PROTEUS_PLATFORM`
  explicitly, use `cmake/toolchains/Proteus.cmake`, isolate output under
  `build/engine/<preset>/`, and keep the default Proteus workspace under
  `build/proteus-workspace/`. `cmake --list-presets` lists all 17 profiles.
- Wii U: configured with the WUT file discovered from `DEVKITPRO`; devkitPPC
  GCC/G++ 16.2.0 selected. `ninja -C build/engine/wiiu` completed the Engine
  default target build with `PROTEUS_ENGINE_ENABLE_GLTF=OFF` and tests/examples
  off. SDL2 core, image, mixer, TTF, and net wrapper libraries compiled; the
  GX2 renderer archive and `proteus_gx2_geometry_link_probe.elf` built. SDK
  configs still emit warnings because they declare shared targets on a static
  console. No target binary was run.
- PS3: `PS3DEV` discovery selected PPU GCC/G++ 7.2.0 at
  `/home/topher/bin/ps3dev/ppu/bin/`; a fresh configure then completed. Its
  SDL2 CMake config had `/home/runner/work/ps3dev/...` include/library paths;
  Proteus now relocates missing SDL2 imported target paths to the discovered
  portlib root while retaining the SDK's static transitive link metadata. The
  SDK's SDL2 2.0.13 headers do not provide `SDL_Vertex`; the Engine conversion
  helper now shares the SDL 2.0.18 guard, and `proteus-gfx-sdl2` compiles.
  `proteus-gfx-rsx` compiled its Cg shader assets and renderer, and
  `proteus_rsx_geometry_link_probe` linked. The complete Engine default target
  set built with glTF/tests/examples explicitly disabled. SDL2_image, TTF, and
  net were absent; SDL2_mixer used raw-library lookup with a warning. No
  console execution or graphics output was tested.
- Android: with `ANDROID_NDK_ROOT=/home/topher/bin/android-ndk-r30`, configure
  selected NDK r30 Clang 21.0.0 for arm64-v8a/API 24. Engine core, action-map,
  Android sensor adapter, and scene libraries built with glTF/tests/examples
  off. The selected roots lack Android SDL2 and JSON packages, so this is not
  an APK or SDL application result.
- glTF dependency: cgltf 1.15 is pinned to
  `360db1a95480fe102ae9c69b27c5d101167ff5ba` and fetched by a CMake
  `ExternalProject` at build time, rather than during toolchain evaluation or
  configure. A fresh Linux configure succeeded with glTF enabled without
  network access. Building `proteus-gltf` attempted the download and failed
  because this environment cannot resolve `github.com`. No cgltf importer
  compile is claimed in this run.
- Original Xbox: the new `xbox` engine preset discovered `/home/topher/bin/nxdk`
  and Clang 18.1.3, but configure's compiler link probe failed: `nxdk-link`
  invokes `lld`, which is missing from PATH and the installed nxdk tree. No
  Xbox executable linked. Xbox One remains a separate Windows UWP/GDK
  feasibility question; see [platform status](platforms/xbox-one.md).
- Verification commands: from `engine/`, `cmake --fresh --preset wiiu
  -DPROTEUS_ENGINE_ENABLE_GLTF=OFF`, `cmake --fresh --preset ps3
  -DPROTEUS_ENGINE_ENABLE_GLTF=OFF`, and `cmake --fresh --preset android-arm64
  -DPROTEUS_ENGINE_ENABLE_GLTF=OFF`; builds used `ninja -C` on the generated
  binary directories. No tests in this section executed target code.

## Physics port builds (2026-12-18)

- Box2D source was fetched from upstream tag `v2.4.1`, commit
  `9ebbbcd960ad424e03e5de6e66a40764c16f51bc`, into `/tmp` only. For both Wii U
  and PS3, configured with the Proteus dispatcher and disabled upstream test,
  testbed, and documentation targets:

  ```sh
  cmake -S /tmp/proteus-physics-sources/box2d \
    -B /tmp/proteus-physics-builds/box2d-wiiu -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE=/home/topher/dev/git/proteus/cmake/toolchains/Proteus.cmake \
    -DPROTEUS_PLATFORM=wiiu -DPROTEUS_SDK_ROOT=/opt/devkitpro \
    -DPROTEUS_WORKSPACE=/tmp/proteus-physics-workspace \
    -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF \
    -DBOX2D_BUILD_UNIT_TESTS=OFF -DBOX2D_BUILD_TESTBED=OFF -DBOX2D_BUILD_DOCS=OFF
  cmake --build /tmp/proteus-physics-builds/box2d-wiiu --target box2d --parallel 2
  cmake --install /tmp/proteus-physics-builds/box2d-wiiu \
    --prefix /tmp/proteus-physics-builds/box2d-wiiu/install
  ```

  The same commands passed for PS3 after replacing `box2d-wiiu` with
  `box2d-ps3`, `wiiu` with `ps3`, `/opt/devkitpro` with
  `/home/topher/bin/ps3dev`, and `--parallel 2` with `--parallel 4`.
  `tests/portlib-probes/box2d-cmake-consumer` then configured and linked against
  each temporary install. The Wii U result is static ELF32 big-endian PowerPC;
  PS3 is static ELF64 big-endian PPU. No hardware or emulator execution was
  performed.
- The shared devkitPro `portlibs/ppc` prefix contains `ppc-box2d` 2.4.1-2 and
  `ppc-ode` 0.16.4-1; the Wii U toolchain reports this prefix in its search
  roots. A CMake consumer linked ODE to a Wii U ELF. GCC 16 reports deprecated
  arithmetic between enum types in ODE headers. No equivalent physics package
  was found in the inspected PS3 `ppu`/`portlibs/ppu` prefixes.
- Bullet 2.88 source at commit `126b6762200b1a9ec8df39b8fd53cb2ad62fb146`
  configured for Wii U with Bullet 3, demos, extras, tests, Python, networking,
  and graphical benchmarks disabled. `LinearMath`, `BulletCollision`, and
  `BulletDynamics` static archives built. The `tests/portlib-probes/bullet-cmake-consumer`
  CMake consumer linked a static ELF32 big-endian PowerPC executable. One
  upstream warning remains: `MAX_ITERATIONS` is redefined in
  `btContinuousConvexCollision.cpp`; no target execution was performed.
- The same Bullet 2.88 profile configured for PS3. The initial source build
  failed because Bullet includes `<memory.h>`, which the installed PS3 sysroot
  does not provide. Reconfiguring with
  `-DCMAKE_CXX_FLAGS=-I/tmp/proteus-physics-shims/ps3` where that directory
  contains a `memory.h` that includes `<string.h>` allowed all 154 Ninja steps
  to complete and produced the three static archives. The consumer needs the
  same include flag; the first consumer attempt without it failed at
  `btSerializer.h`, then the retry linked successfully to an ELF64 big-endian
  PPU executable. This validates the toolchain and a temporary workaround,
  not a distributable PS3 port recipe. PS3 SDK emits a CMake deprecation
  warning for its vendor toolchain's `cmake_minimum_required(VERSION 2.8)`.
  No target execution was performed.

## OpenSceneGraph source probe (2026-12-19)

- Fetched official upstream tag `OpenSceneGraph-3.6.5` to `/tmp` at commit
  `a827840baf0786d72e11ac16d5338a4ee25779db`. No OSG files were added to the
  Engine or vendored into Proteus.
- Linux configured through the Proteus dispatcher with applications,
  examples, plugins, deprecated serializers, and docs disabled. `osg` and
  OpenThreads were built statically at `-O0`: all 181 Ninja steps passed.
  GCC 13 emitted deprecated-copy and overloaded-virtual warnings. An
  independent Group/Geode consumer first failed to link because the archive
  references GL symbols, then linked with `-lGL` and ran successfully.
- Rechecked every Engine preset profile. Cross configurations force
  `OPENTHREADS_ATOMIC_USE_MUTEX=ON` to prevent OSG from trying to execute
  target atomic probes. GameCube and Wii used devkitPPC GCC/G++ 16.2.0 and
  configured/generated successfully. The full GameCube build compiled 56 OSG
  objects before `GLExtensions.cpp` failed because upstream includes
  unavailable `dlfcn.h`; the full Wii build was stopped after eight objects,
  and a focused `GLExtensions.cpp` compile reproduced the same missing header.
  Switch likewise configures but its focused `GLExtensions.cpp` compile fails
  on missing `dlfcn.h`. These are source compile failures, not successful OSG
  builds.
- Wii U configured with devkitPPC but CMake generation fails because OSG
  references `OPENGL_INCLUDE_DIR-NOTFOUND`. PS3 configuration reaches target
  generation but requires the missing desktop `OPENGL_INCLUDE_DIR` and
  `OPENGL_gl_LIBRARY`. Vita generation fails on `OPENGL_gl_LIBRARY-NOTFOUND`;
  3DS fails on `OPENGL_INCLUDE_DIR-NOTFOUND`. No OSG archive was built for
  these targets.
- Original Xbox reaches CMake's compiler link check, where `nxdk-link` fails
  because `lld` is missing. PS4, PSP, Xbox 360 LibXenon/XSDK, PS2, Dreamcast,
  and Windows stop at SDK/toolchain discovery because their required roots or
  wrapper toolchains are unavailable in this environment.
- Android arm64 configured through `ANDROID_NDK_ROOT` using NDK r30/Clang 21
  and GLES2. Static `libosg.a` and `libOpenThreads.a` built successfully. An
  independent Group/Geode consumer linked with those archives and GLESv2,
  producing an AArch64 Android executable; it was not run on a device or
  emulator.
- `tests/osg-probes/build-core.sh` records all Engine preset profiles and can
  build either the full OSG core or one named source object for a focused
  compatibility probe. Linux and Android are the only full OSG source builds
  that passed; the Android consumer linked but was not run. No console OSG
  archive, independent link, renderer bridge, or hardware output passed.

## Bullet angular velocity and material API (2026-12-19)

- Added finite-checked angular-velocity get/set to the optional Bullet-backed
  C++ API and stable C ABI. A Linux simulation test verifies the stored value
  and observes a quaternion orientation change after stepping; non-finite
  input and stale handles are rejected.
- `cmake --build build/engine/bullet-linux --parallel 2` and the full CTest
  suite passed (39/39). The installed `ProteusEngine` C-only consumer configured,
  compiled, linked and passed its CTest check from `/tmp`.
- The refreshed C ABI consumer compiled and linked for Android arm64 (NDK r30),
  GameCube, Wii, Wii U and PS3. `file` identified AArch64 Android PIE, static
  big-endian PPC ELF32 for GameCube/Wii/Wii U, and big-endian PPU ELF64 for PS3.
  These artifacts were not executed on target hardware or an Android device.
- Added per-body friction and restitution get/set methods to the C++ and C APIs.
  Friction must be finite and nonnegative; restitution must be finite and in
  `[0,1]`. The Bullet C++ and C ABI tests cover set/get, invalid ranges, and
  stale handles. The refreshed 39-test Engine suite passed, and the installed
  C-only consumer configured, linked, and passed its test. C ABI consumers
  rebuilt for Android arm64, GameCube, Wii, Wii U, and PS3; artifact formats
  match the expected AArch64 Android PIE and big-endian PPC ELF32/ELF64 targets.
  These target outputs were not executed.
- A separate host world drops a unit-restitution sphere onto a static floor and
  verifies upward velocity after contact; the focused
  `physics3d_bullet_world` CTest passed. Target physics response remains
  unverified.
- A paired host test compares a box sliding on zero-friction and unit-friction
  floors for 120 fixed steps; the higher-friction case loses more than half its
  horizontal speed. The focused Bullet world CTest passed. Console response
  remains unverified.
- Added read-only contacts from the latest completed step. The C++ snapshot
  contains Proteus body handles, world position, normal, distance, and normal
  impulse; the C ABI uses a fixed-width record without exposing Bullet types.
  Host tests find contacts after bodies settle and verify an empty C query and
  out-of-range rejection. Both physics tests pass, and C ABI consumers compile
  and link for Android arm64, GameCube, Wii, Wii U, and PS3. These outputs were
  not run on target hardware. The installed C-only consumer also links and runs
  the contact-count/query API against the installed package.

## ECS dependency portability probe (2026-12-18)

- EnTT v3.14.0 was fetched at tag commit
  `4a2d1a8541228a90e02a873dba6a980506c42c03`. The `probe-entt-consumer` target
  compiled and linked through `cmake/toolchains/Proteus.cmake` on Wii U with
  devkitPPC GCC/G++ 16.2.0 and PS3 with PS3Dev GCC/G++ 7.2.0. `file` identifies
  the outputs as static ELF32 big-endian PowerPC and ELF64 big-endian PPU,
  respectively. The consumer stores a Position component and explicit parent
  entity relationship. Neither executable was run on target.
- On Linux with GCC/G++ 13.3.0, the EnTT and Flecs consumer executables both
  built and returned success. Flecs compiled its C99 amalgamation and used its
  C++17 entity/component API; this host run does not imply console support.
- Flecs v4.2.0 was fetched at tag commit
  `6566d4b7bdc597d0b74d5e0a4104d4ae6ac49402`. On Wii U, the C99 amalgamation
  fails before linking because its OS implementation selects `execinfo.h` for
  unknown targets not marked Windows, Android, or WASM; devkitPPC has no such
  header. No source patch or false target macro was applied. PS3 Flecs remains
  untested.
- Reproducer: `tests/ecs-probes/README.md` and
  `tests/ecs-probes/build-console.sh`. The probe is an isolated consumer and
  does not add an ECS dependency to Engine.

## Physics library source probes (2026-12-18)

- Jolt Physics v5.2.0 (commit
  `a63aa3b8e24cf95f3fab2613f9a3015b164ef62c`, MIT) was configured with its
  tests, samples, viewer, profiler, debug renderer, LTO, and extra x86 SIMD
  disabled. Wii U compilation fails in Jolt headers at `Unsupported CPU
  architecture` and `Unknown platform`. On PS3, the upstream CMake adds
  `-pthread` to the consumer and library; PS3Dev GCC 7.2 rejects that option.
  No Jolt library or linked console consumer was produced.
- ReactPhysics3D v0.10.2 (commit
  `cd958bbc0c6e84a869388cba6613f10cc645b3cb`, zlib license) compiled all 88
  library objects for Wii U with devkitPPC GCC/G++ 16.2.0. The consumer link
  failed because `posix_memalign` is undefined in the SDK. Upstream also emits
  warnings for ignoring its return value, plus a control-reaches-end warning.
  On PS3 with PS3Dev GCC/G++ 7.2.0, source compilation failed on unavailable
  `std::to_string` references in ReactPhysics3D headers and source. No PS3
  library or consumer executable was produced.
- Reproducer: `tests/physics-probes/README.md` and
  `tests/physics-probes/build-console.sh`. No upstream source was modified;
  these probes do not integrate physics into Engine or establish runtime
  behavior.

## Optional Box2D Engine adapter (2026-12-19)

- Enabled `PROTEUS_ENGINE_ENABLE_BOX2D=ON` with local source override
  `/tmp/proteus-physics-sources/box2d` at pinned Box2D 2.4.1 commit
  `9ebbbcd960ad424e03e5de6e66a40764c16f51bc`. CMake disabled Box2D tests,
  testbed, and docs; the Engine fetch path uses the same full commit under
  `${CMAKE_BINARY_DIR}/_deps` and remains disabled by default.
- Linux GCC/G++ 13.3.0 built the optional library, C++ test, and C ABI test.
  `ctest --test-dir build/engine/linux -R 'physics2d_box2d_(world|c_abi)'
  --output-on-failure` passed both. The C++ test checks fall/collision/settling,
  invalid dimensions and timesteps, body destruction, and non-finite gravity;
  the C test checks API versioning, creation, stepping, invalid arguments, and
  stale handles.
- Installed the Engine and Box2D packages to `/tmp/proteus-box2d-engine-install`.
  An independent C-only consumer used `find_package(ProteusEngine CONFIG REQUIRED)`,
  linked `Proteus::proteus-physics2d-box2d`, and ran successfully.
- Wii U with devkitPPC GCC/G++ 16.2.0 and PS3 with PS3Dev GCC/G++ 7.2.0 each
  compiled Box2D, the Proteus adapter, and both C++ and C ABI probes. `file`
  identifies the outputs as static ELF32 big-endian PowerPC and ELF64 big-endian PPU.
  Target binaries were not run. Wii U emitted vendor SDL2 package warnings
  unrelated to Box2D; PS3 also lacks the optional scene JSON package in this
  configured prefix.
- Full native Engine build initially attempted cgltf FetchContent and could
  not resolve GitHub because network DNS was unavailable. Reconfiguring this
  local validation with `PROTEUS_ENGINE_ENABLE_GLTF=OFF` allowed the remaining
  host Engine targets to build. This does not change the default glTF setting.

## Box2D additional target builds (2026-12-19)

- Used the same pinned Box2D 2.4.1 source override and the Engine's
  `PROTEUS_ENGINE_BUILD_PHYSICS_PROBES=ON` target. Configured independent fresh
  binary directories with glTF/OpenGL, Engine tests, and examples disabled,
  then built `proteus_physics2d_box2d_c_test`.
- Android arm64 used `ANDROID_NDK_ROOT=/home/topher/bin/android-ndk-r30`,
  ABI `arm64-v8a`, API 24, and Clang 21.0.0. The Box2D source, Proteus
  adapter, and C consumer compiled and linked. `file` identifies an AArch64
  little-endian PIE using the Android system linker. It was not packaged into
  an APK or run on a device; this profile reports SDL2 and media dependencies
  unavailable.
- GameCube and Wii used `/opt/devkitpro`, devkitPPC GCC/G++ 16.2.0, and the
  pinned source. Both built the Box2D archive, Proteus adapter, and C consumer;
  `file` identifies static ELF32 big-endian PowerPC executables. Neither was
  run on hardware.

## Box2D Node2D scene integration (2026-12-19)

- Added `proteus-physics2d-scene` as an optional bridge from enabled
  `PhysicsBody2DComponent`s to Box2D boxes. `Node2D::global_transform()` now
  composes ancestor position, rotation, and scale. The bridge currently accepts
  only unit-scale, non-sheared body hierarchies, synchronizes simulated world
  position and radians back to node-local coordinates, and cleans up bodies on
  node removal or disable.
- Scene JSON and the Inspector now author 2D box half-extents, dynamic/static
  mode, density, and enabled state. The generated SDL2 application links and
  advances the optional 2D scene physics target when it is installed.
- Linux GCC/G++ build with Box2D 2.4.1 passed the complete Engine suite,
  **38/38**, including `physics2d_scene_sync` and runtime JSON validation of
  valid and invalid 2D collider properties. Workbench GUI rebuilt and the
  `project_manifest` and `external_cmake_pipeline` tests passed **2/2**, with
  assertions for generated 2D physics linkage and stepping.
- At the initial integration checkpoint, the Wii U build compiled/linked `proteus-physics2d-scene` and
  `proteus-scene-json`; PS3 compiled/linked the scene adapter. PS3 currently
  has no configured JsonCpp, so its scene JSON target is unavailable. No target
  binaries were executed.
- Installed the Box2D-enabled Linux Engine to `/tmp/proteus-2d-engine-install`,
  generated an empty-directory project with `proteus --init`, and configured
  and built its generated SDL2 application against the installed package. Added
  a Box2D body to the generated main scene and ran three SDL dummy-driver
  frames; it loaded the scene, started its sample audio, advanced physics, and
  exited successfully. The package is host/Linux-only and this is not a console
  sample build.

## Box2D 2D scaled scene colliders (2026-12-19)

- Extended the Box2D world query API with a touching-contact count. The
  Node2D scene bridge now captures positive axis scales for box dimensions and
  accepts non-uniform scale if parent and world bases remain orthogonal and
  right-handed. Degenerate, mirrored, and sheared transforms fail before body
  registration. Scale edits after registration do not rebuild the shape.
- Added a non-uniformly scaled floor/body overlap regression that checks for an
  actual Box2D contact and verifies authored node scale remains intact. A
  non-uniform parent with a rotated child verifies shear rejection.
- Linux Engine build succeeded and CTest passed **38/38**, including the
  updated `physics2d_scene_sync` regression.
- Wii U rebuilt and linked `proteus-physics2d-scene` and
  `proteus-scene-json`; PS3 rebuilt and linked `proteus-physics2d-scene`.
  These are cross-compile checks only; no target binaries were run.

## Engine value type probes (2026-12-19)

- Extended `engine_types_test.cpp` to exercise nil and typed `Variant` values,
  exact type queries, heterogeneous `Array` contents, insertion-ordered
  `Dictionary` lookups, and nested Dictionary/Variant storage.
- Linux GCC/G++ passed the `engine_types` CTest. The same target compiled and
  linked with the installed devkitPPC Wii U SDK as a static ELF32 big-endian
  PowerPC executable and with PS3Dev as a static ELF64 big-endian PPU
  executable. Neither cross-built executable was run.
- Rebuilt the configured Linux Engine with the optional Box2D adapter enabled;
  the full CTest suite passed 22/22 tests, including physics, C ABI, runtime
  scene loading, SDL rendering/input, and portable graphics state checks.
- `PROTEUS_ENGINE_BUILD_TESTS=ON` now adds the portable type probe to cross
  configurations while keeping host-only CTest registration and graphics
  runtime tests off target. This is not evidence of Godot ABI or serialization
  compatibility; the type API remains Proteus-owned.

## Scene component lifecycle (2026-12-19)

- `Node::process` snapshots component and child counts and accesses entries by
  index. Components and children appended by callbacks are not processed until
  the next frame, avoiding iterator invalidation during vector growth. A child
  removal request on a node currently being processed returns an empty pointer.
- Linux CTest `scene_component_lifecycle` passes coverage for component lookup,
  enabled state, callback-driven component and child creation, and next-frame
  activation. The linked probe builds as static ELF32 big-endian PowerPC for
  Wii U and static ELF64 big-endian PPU for PS3; neither was executed.

## SDL2 file service (2026-12-19)

- Added `Proteus::proteus-filesystem-sdl2`, a separate static library with a C
  ABI for whole-file binary reads/writes, size/existence queries, and matching
  allocation release. It uses SDL_RWops, keeping platform-specific file
  handles out of the public API.
- Linux GCC/G++ passed the service test for binary bytes including NUL and
  `0xff`, empty files, size/existence, missing files, invalid arguments, and
  output reset on read failure. The complete configured Engine CTest suite
  passed 23/23 tests.
- Installed the Engine under `/tmp/proteus-filesystem-engine-install`; a
  separate C-only `find_package(ProteusEngine)` consumer built and ran.
- Wii U and PS3 each built and linked the service plus C ABI probe against the
  platform SDL2 port, producing static big-endian ELF32 PowerPC and ELF64 PPU
  executables. Neither was run. This does not verify target filesystem
  permissions, Android asset packaging, or hardware behavior.

## Portable core clock and logging (2026-12-19)

- Added `proteus_time_monotonic_ns()` using `std::chrono::steady_clock` and
  `proteus_log_write()` with four validated severity levels and stderr output.
  These APIs add no SDL dependency and are part of `Proteus::proteus-engine`.
- Linux CTest checks monotonic nondecreasing samples and valid/invalid logging
  inputs. Wii U and PS3 compile and link the same C ABI probe into static
  big-endian PowerPC/PPU executables. Neither was run.
- Reinstalled `Proteus::proteus-engine` to
  `/tmp/proteus-core-services-install`; an independent C-only CMake consumer
  called the clock and logger successfully.
- Threads, synchronization, sleep, custom allocation, memory telemetry, and
  log callbacks/filters remain unimplemented.

## SDL2 thread and mutex service (2026-12-19)

- Added `Proteus::proteus-threading-sdl2` with a C ABI for thread creation,
  join/detach, mutex lock/try-lock/unlock, condition-variable wait/signal/
  broadcast, millisecond sleep, and error retrieval. Handle
  consumption and mutex destruction requirements are documented in
  `docs/engine/threading.md`.
- Linux host concurrency tests passed, including a competing-thread busy
  try-lock case, condition-variable predicate wait/signal, 2 ms sleep, and
  10,000 protected counter increments. The full configured Engine CTest suite
  passed 25/25 tests.
- Installed the Engine and built/ran an independent C-only consumer linked to
  `Proteus::proteus-threading-sdl2`.
- C ABI link probes built for Wii, GameCube, Wii U, and PS3. `file` identifies
  static ELF32 big-endian PowerPC outputs for Wii/GameCube/Wii U and static
  ELF64 big-endian PPU for PS3. None of the target executables was run.
- The module does not yet provide semaphores, cancellation, or runtime evidence
  on console hardware.

## Configured Engine platform rebuilds (2026-12-19)

Rebuilt the current configured Engine target trees with
`cmake --build build/engine/<platform> --parallel 2`. All five commands exited
successfully:

- GameCube, Wii, and Wii U used devkitPPC GCC/G++ 16.2.0. Each build produced
  the Engine and SDL2 support archives plus its configured test and link-probe
  executables. Wii/GameCube GX geometry probes and Wii U GX2 geometry probe
  were linked. Wii U had `PROTEUS_ENGINE_BUILD_GX2_RENDERER=TRUE`.
- PS3 used PS3Dev PPU GCC/G++ 7.2.0. The Engine and support archives built,
  including `libproteus-gfx-rsx.a` and the RSX geometry link probe, with
  `PROTEUS_ENGINE_BUILD_RSX_RENDERER=TRUE`.
- Android arm64 used NDK r30 Clang 21.0.0. The available Engine core/scene
  targets built. Configure reported that SDL2 and JsonCpp were absent, so SDL2
  support targets and runtime scene JSON were skipped. This is not an Android
  app/APK build.
- glTF was disabled in these target trees. The console test executables were
  only compiled and linked; none were run. No packaging, emulator, or hardware
  result is established by these builds.
- The configured Xbox tree remains unable to configure/link because nxdk's
  linker wrapper cannot find `lld`; other SDK profiles without local build
  trees were not included in this run.

## Android SDL2 and runtime JSON dependency follow-up (2026-12-19)

- Built official SDL2 2.32.0 commit
  `7a44b1ab002cee6efa56d3b4c0e146b7fbaed80b` from the existing local source
  cache using the public Proteus Android toolchain, NDK r30 / Clang 21.0.0,
  `arm64-v8a`, and API 24. The static archive and headers were installed only
  under `build/proteus-workspace/platforms/android/`; no SDK or global prefix
  was modified.
- Reconfigured the Android Engine preset with the local pinned JsonCpp 1.9.6
  source checkout and SDL2 overlay. SDL2_image 2.8.4 commit
  `4641fd73853a60a448a2f352a865633bec6140e8` was built static with the stb
  backend and PNG/JPEG options enabled, then installed into the same overlay.
  Configure found SDL2 and compiled
  `proteus-sdl2`, `proteus-filesystem-sdl2`, `proteus-threading-sdl2`,
  `proteus-gfx-sdl2`, `proteus-gfx`, `proteus-raylib-sdl2`, `proteus-ui-sdl2`,
  `proteus-scene-json`, and `proteus-sdl2-image`. With Engine tests enabled,
  all Android test and C ABI probe targets linked.
- Installed the Engine package to the Android overlay. A separate C-only
  consumer configured through `find_package(ProteusEngine)` and linked
  `Proteus::proteus-threading-sdl2`; `file` identified the consumer as an
  AArch64 Android ELF using `/system/bin/linker64`. A second installed C-only
  consumer linked `Proteus::proteus-sdl2-image` to the same ABI. The SDL2_image
  CMake resolver used a raw-library fallback, which it warned about; that
  specific static consumer link passed.
- No Android executable was run. SDL2_image, mixer, TTF, net, a packaged APK,
  and Android Java activity integration remain unverified at runtime. glTF was
  disabled.
- Reproduction commands and the source profile are in
  `docs/platforms/android.md`; the catalog entry is metadata for the recipe,
  not a claim that Workbench source recipes execute transactionally.

## Android SDL2_mixer WAV/MP3 profile (2026-12-19)

- Built SDL2_mixer 2.8.0 commit
  `a37e09f85d321a13dfcf0d4432827ee09beeb623` with NDK r30 / Clang 21.0.0 for
  arm64-v8a/API 24. The static profile enables streaming WAV and bundled
  minimp3 while disabling unrelated codecs. The archive exports
  `Mix_MusicInterface_MINIMP3` and `Mix_Init` symbols.
- Installed SDL2_mixer and the Engine's `proteus-sdl2-mixer` adapter to the
  Android workspace overlay. An independent C-only `find_package` consumer
  linked `Proteus::proteus-sdl2-mixer` as an AArch64 ELF using
  `/system/bin/linker64`; it was not run.
- The upstream SDL2_mixer 2.8.0 vendored-mode package config calls
  `include(PkgConfigHelper)` without locating that file beside its config.
  Proteus's SDL companion resolver now temporarily prepends selected package
  config paths to `CMAKE_MODULE_PATH` while loading the config. Android Engine
  configure/build and the installed consumer pass with the fix. Host CTests
  `portlib_repos` and `find_sdl2_target_prefix` also pass.
- Copied SDL2_mixer's bundled minimp3 `CC0-1.0` license to the Android overlay
  separately from SDL2_mixer's Zlib license. WAV/MP3 playback and the audible
  output path remain unverified without an Android device/emulator.

## Android SDL2_ttf and FreeType profile (2026-12-19)

- Built SDL2_ttf 2.24.0 commit
  `2a891473eaf05ba1707a4b7913e6c4db7de7458a` and its bundled FreeType commit
  `12c5e620858bd503731091e9371d06c0a3e7c967` for arm64-v8a/API 24 with NDK
  r30 / Clang 21.0.0. Static SDL2_ttf and FreeType archives were installed in
  the Proteus Android workspace overlay; HarfBuzz was disabled.
- Reconfigured and built the Engine with its SDL2_ttf adapter, then installed
  it into the same overlay. An independent installed C-only consumer linked
  `Proteus::proteus-sdl2-ttf` into an AArch64 Android ELF using
  `/system/bin/linker64`. The executable was not run.
- Copied FreeType's bundled FTL notice to
  `share/licenses/SDL2_ttf/FreeType-FTL-LICENSE`; this is separate from
  SDL2_ttf's Zlib license. Font loading, glyph rendering, APK packaging, and
  device output remain unverified.

## Android APK native shared-SDL2 profile (2026-12-19)

- Built and installed SDL2 2.32.0 as `libSDL2.so` for arm64-v8a/API 24 with
  NDK r30 / Clang 21.0.0 into the separate
  `build/proteus-workspace-android-apk/platforms/android` overlay. The regular
  Android Engine profile remains static SDL2; these profiles use separate
  build and install directories.
- Built SDL2_image 2.8.4 (stb PNG/JPEG), SDL2_mixer 2.8.0 (WAV/minimp3), and
  SDL2_ttf 2.24.0 with bundled FreeType against that shared SDL2 prefix. The
  Engine and testbed sample were configured through the Proteus Android
  dispatcher, and the sample linked successfully as `libmain.so` after all
  three companion adapters were installed. Earlier link attempts exposed
  missing TTF and image adapter symbols; the complete media profile resolved
  those errors.
- `file` identifies both `libmain.so` and `libSDL2.so` as AArch64 Android ELFs.
  `readelf -d libmain.so` reports `DT_NEEDED: libSDL2.so`; SDL2_image, mixer,
  TTF, FreeType, and Proteus archives are statically linked into `libmain.so`.
  The resulting ELF was not run or packaged into an APK.
- The local SDK has Android API platforms only through 33, Java 21, no Gradle
  executable, and no SDL2 `android-project` with `SDLActivity.java`. Thus the
  documented template's API-35 Gradle APK build remains unverified.

## Optional Bullet Engine adapter (2026-12-19)

- Added `PROTEUS_ENGINE_ENABLE_BULLET=ON`, pinned to upstream commit
  `126b6762200b1a9ec8df39b8fd53cb2ad62fb146` (Bullet 2.88). The build disables
  Bullet 3, demos, tests, extras, shared libraries, and excludes unrelated
  soft-body/inverse-dynamics targets from the default build. An existing
  checkout can be supplied with `PROTEUS_BULLET_SOURCE_DIR`; otherwise
  FetchContent uses the pinned revision under the Engine binary `_deps`.
- The new `proteus::physics::PhysicsWorld3D` wraps Bullet with private
  implementation ownership, 64-bit Proteus body handles, axis-aligned box and
  sphere bodies, normalized quaternion orientation, linear velocity, current
  position, and bounded fixed-substep stepping. The separate
  `Proteus::proteus-physics3d-bullet` target has a C++
  API and stable C ABI; public headers contain no Bullet types.
- Linux command: configure `engine` into `build/engine/bullet-linux` with
  `-DPROTEUS_ENGINE_ENABLE_BULLET=ON`
  `-DPROTEUS_BULLET_SOURCE_DIR=/tmp/proteus-physics-sources/bullet`
  `-DPROTEUS_ENGINE_ENABLE_GLTF=OFF`, build, then run CTest. Full Engine CTest
  passed **39/39**, including simulation, invalid-argument, body lifetime,
  and C ABI checks. The Engine installed to `/tmp/proteus-bullet-install`; the
  C-only `tests/consumer/physics3d.c` consumer configured with
  `-DCMAKE_PREFIX_PATH=/tmp/proteus-bullet-install`, linked, and ran.
- Wii U command: configure with `PROTEUS_PLATFORM=wiiu`,
  `PROTEUS_ENGINE_ENABLE_BULLET=ON`, the same source override, tests off, and
  `PROTEUS_ENGINE_BUILD_PHYSICS_PROBES=ON`; build
  `proteus_physics3d_bullet_c_test`. Bullet 2.88 and the Engine adapter
  compiled, and the C consumer linked as a statically linked big-endian ELF32
  PowerPC executable. It was not run.
- PS3 command: configure with `PROTEUS_PLATFORM=ps3`, the same Bullet options,
  tests off, physics probes on, and
  `-DCMAKE_CXX_FLAGS=-I/tmp/proteus-physics-shims/ps3`; build
  `proteus_physics3d_bullet_c_test`. The shim at that temporary path provides
  `memory.h` by including `<string.h>`. Bullet and the Engine adapter
  compiled, and the C consumer linked as a statically linked big-endian ELF64
  PPU executable. It was not run. The PS3 SDK toolchain and Bullet source emit
  CMake deprecation warnings; Bullet also warns that `MAX_ITERATIONS` is
  redefined in `btContinuousConvexCollision.cpp`.
- Android command: configured `engine` into `build/engine/bullet-android-arm64`
  with NDK r30 from `ANDROID_NDK_ROOT`, ABI `arm64-v8a`, and API 24, then built
  `proteus_physics3d_bullet_c_test`. Bullet's three static archives, the
  Proteus adapter, and the C consumer compiled/linked. `file` and `readelf`
  identify an AArch64 little-endian PIE with only `libm.so`, `libdl.so`, and
  `libc.so` as dynamic dependencies. It was not packaged into an APK or run on
  a device.
- Expanded the Bullet adapter with a sphere collider in both C++ and C APIs.
  The Linux Bullet simulation test verifies that dynamic boxes and spheres
  settle on a static floor; the C ABI test verifies sphere creation and rejects
  a zero radius. Both physics CTests pass. Installed the Engine to
  `/tmp/proteus-bullet-sphere-install`; the independent C-only consumer
  configured, linked, and ran against the installed package with both shapes.
  Rebuilt the C consumer for GameCube, Wii, Wii U, and PS3. GameCube/Wii use
  separate 158-step Engine configurations that compile all three Bullet source
  archives; `file` confirms static big-endian PPC ELF32 outputs. Wii U and PS3
  are also statically linked big-endian PPC ELF32 and PPU ELF64 outputs. None
  of these binaries was executed. The Android consumer described above also
  remains unexecuted. The quaternion C ABI was added afterward and all five
  target consumers were rebuilt and linked successfully.
- Added `set_rotation`/`get_rotation` to the Bullet C++ and C interfaces using
  normalized `x,y,z,w` quaternions; setters update Bullet's rigid-body
  transform, interpolation transform, motion state, broadphase AABB, and
  activation. Linux tests cover non-normalized input, normalized round-trip,
  zero/non-finite quaternion rejection, and stale handles. The installed
  C-only consumer using the new API configured,
  linked, and ran from `/tmp/proteus-bullet-rotation-install`. Android,
  GameCube, Wii, Wii U, and PS3 C consumers all rebuilt and linked afterward.
  `file` still identifies AArch64 PIE, PPC ELF32, and PPU ELF64 outputs as
  expected; no target binary was run.
- These builds validate source compilation and executable linking only.
  Physics runtime behavior, performance, memory use, and collision results
  remain unverified on Android and console hardware. Linux tests validate
  quaternion normalization and retrieval, but rotational collision behavior
  is not yet tested. Collision callbacks, additional shapes, joints, scene
  serialization, and integration with scene nodes are not implemented.

## Tracked PS3 Bullet compatibility include (2026-12-19)

The earlier PS3 Bullet commands above used a temporary `/tmp` include path.
That workaround is superseded by `engine/compat/ps3/memory.h`, which includes
the PS3 SDK's `<string.h>` declarations for Bullet's legacy `<memory.h>`
include. CMake adds that directory only to the three pinned Bullet targets,
the Proteus Bullet adapter, and the independent Bullet consumer when
`PROTEUS_PLATFORM=ps3`; upstream source remains untouched.

- Reconfigured `build/engine/ps3` with `cmake -S engine -B build/engine/ps3
  -DCMAKE_CXX_FLAGS=` and rebuilt `proteus_physics3d_bullet_c_test`. All 157
  Bullet, Engine, and consumer compile/link steps passed with PS3Dev GCC/G++
  7.2.0. `file` reports a statically linked ELF64 big-endian PPU executable.
- Configured and built `tests/portlib-probes/bullet-cmake-consumer` with the
  Proteus PS3 toolchain, `PROTEUS_PLATFORM=ps3`, and no CXX flags. It linked
  against the just-built Bullet archives as a static ELF64 big-endian PPU
  executable, proving the standalone consumer also gets the scoped include.
- Neither executable was run on PS3 hardware. The vendor toolchain still emits
  its CMake minimum-version deprecation warning, and Bullet retains its
  `MAX_ITERATIONS` macro redefinition warning.

## Bullet capsule shape (2026-12-19)

Added a Y-axis capsule collider with positive radius and cylinder-height
validation to the Bullet-backed C++ and stable C APIs. The host simulation
test covers creation, invalid zero dimensions, and destruction. The complete
Engine suite passed 39/39 CTests; the installed C-only package consumer also
created a capsule and passed. Updated C ABI consumers compile and link for
Android arm64 (NDK r30), GameCube, Wii, Wii U, and PS3; `file` identifies the
expected AArch64 PIE, PPC ELF32, and PPU ELF64 outputs. No target binary was
executed, so character-controller behavior and target physics remain
unverified.

## Bullet ray queries (2026-12-19)

Added closest-hit segment raycasts to the Proteus C++ and C APIs. The result
reports hit/miss, Proteus body handle, world position, surface normal, and
normalized segment fraction. Non-finite and zero-length segments are rejected;
a valid miss is a successful query with `hit=0`. Linux physics tests pass for
capsule hits, misses, and invalid endpoints, the full Engine suite passes
39/39 CTests, and the installed C-only consumer links and runs the raycast.
Updated C ABI consumers compile and link for Android arm64, GameCube, Wii,
Wii U, and PS3; the outputs were not run on target hardware or a device.

## Bullet position teleport (2026-12-19)

Added position updates through the Proteus C++ and C APIs. The implementation
updates Bullet's world and interpolation transforms, motion state, broadphase
AABB, and activation. Linux tests cover finite round-trip, non-finite rejection,
and stale handles; the full Engine suite passes 39/39 CTests. The installed
C-only consumer also sets and reads a position. Updated C ABI consumers compile
and link for Android arm64, GameCube, Wii, Wii U, and PS3; target execution is
unverified.

## Bullet physics scene bridge (2026-12-19)

- Added the optional `proteus-physics3d-scene` C++ target. `PhysicsBody3DComponent`
  stores a collider shape, dimensions, mass, and stable component ID without
  retaining node or Bullet pointers. `PhysicsScene3D` discovers active
  components, creates their bodies, syncs initial and simulated position and
  quaternion to `Node3D`, and destroys registrations when a component is
  disabled or removed from the scene.
- The initial bridge treated supported rigid-body transforms as world
  transforms; nested rigid transforms were added afterward and are recorded
  below. Collider properties were connected to schema-v1 JSON and the Editor
  later in this verification section.
- Configured a separate Linux Engine build with Bullet 2.88 from
  `/tmp/proteus-physics-sources/bullet`, then built
  `proteus_physics3d_bullet_test`, `proteus_physics3d_bullet_c_test`, and
  `proteus_scene_physics3d_test`. CTest passed all three: Bullet simulation,
  stable C ABI, and scene creation/rotation/position/removal behavior. The
  pinned Bullet source emitted its existing CMake policy/deprecation warnings
  and `MAX_ITERATIONS` macro redefinition warning.
- Extended `Node3D::global_transform()` to compose spatial ancestors. The
  Bullet scene bridge now converts simulated world poses back into node-local
  coordinates for translated and rotated hierarchies. Its test checks the
  composed initial pose, falling-body synchronization, and explicit rejection
  of unsupported transforms. A later scale increment is recorded below.
- Scene collider configuration now carries friction, restitution and 16-bit
  collision layer/mask values. The JSON loader validates those values and the
  Inspector exposes them. `PhysicsScene3D` applies materials and Bullet group
  and mask filters to each body. Linux tests verify that non-reciprocal masks
  suppress contacts, reciprocal masks restore them, and malformed bitfields
  are rejected, including through `PhysicsScene3D` component attachment. The
  updated Bullet-enabled Engine suite passed **38/38**. The Workbench suite
  passed **15/15** and the GUI rebuilt after Inspector range validation was
  added. Wii U compiled/linked the scene adapter and JSON loader; PS3
  compiled/linked the scene adapter. No target execution was performed.
- Added support for positive uniform scale on body and ancestor transforms.
  The bridge extracts cumulative scale, applies it to box half-extents, sphere
  radius, and capsule radius/height, and preserves local node scale while
  synchronizing simulated position and orientation. The Linux scene test
  verifies contact between a scaled sphere and scaled box, preserved local
  scale, and rejection of non-uniform scale. The full Bullet-enabled Linux
  suite passed **38/38**. The updated scene adapter compiled and linked with
  the configured Wii U and PS3 toolchains. These are target compile/link checks
  only; console runtime and hardware behavior remain unverified. Collider scale
  is captured at body registration, so dynamic scale edits do not resize an
  existing Bullet shape.
- The complete configured Bullet-enabled Linux Engine CTest suite passed
  **38/38**. After installation, the independent package consumer rebuilt
  against the final install and passed **1/1** CTest.
- The same `proteus-physics3d-scene` target compiled and linked after CMake
  reconfiguration with the configured Wii U (`/opt/devkitpro/cmake/WiiU.cmake`)
  and PS3 (`/home/topher/bin/ps3dev/ps3.toolchain.cmake`) profiles, against
  their respective Bullet/Engine/Scene archives. These are static-library
  compile/link results only; no target application was linked or run on
  console hardware.
- Installing the fully built Bullet-enabled Linux Engine initially exposed
  that `CMAKE_SKIP_INSTALL_RULES=ON` suppressed Bullet's generated install
  script while the Engine installer still included it. Removed that toggle;
  upstream Bullet's `INSTALL_LIBS=OFF` and `INSTALL_CMAKE_FILES=OFF` already
  prevent upstream payload installation. `cmake --install` then completed, and
  an independent `find_package(ProteusEngine)` consumer using
  `Proteus::proteus-physics3d-scene` compiled, linked, and passed its CTest.
- Extended the runtime scene JSON loader and Editor Inspector to persist and
  author collider shape, dimensions, mass, and enabled state using the existing
  schema-v1 string-property format. With Bullet enabled, the loader attaches
  `PhysicsBody3DComponent`; otherwise these fields remain preserved metadata.
- Generated app projects now conditionally link the installed
  `Proteus::proteus-physics3d-scene` target and advance its driver each frame
  using `proteus_time_monotonic_ns()` with a 250 ms elapsed-time cap. Verified
  by initializing a sample project, adding a serialized sphere collider,
  configuring/building against `/tmp/proteus-physics-scene-install`, and
  running three SDL dummy-driver frames; the app loaded its scene and autoplay
  audio and exited successfully.
- The Wii U Engine build compiled and linked `proteus-scene-json` against
  JsonCpp, Bullet scene physics, and the Wii U toolchain. No Wii U executable
  was run. PS3's current configured Engine has no JsonCpp package, so the
  physics-aware scene JSON loader is unavailable in that profile.

## Bullet non-uniform scene collider scale (2026-12-19)

- `PhysicsScene3D` now extracts positive orthogonal body-local scale and applies
  it independently to box half-extents. Y-axis capsules permit independent
  vertical scale while requiring equal X/Z radial scale; non-uniformly scaled
  spheres fail with an explicit diagnostic. Parent transforms remain uniform
  to ensure simulated rotation cannot introduce shear. Mirrored, degenerate,
  and sheared local transforms are rejected. Scale changes after registration
  do not resize an existing collider.
- Linux Bullet-enabled Engine build passed, and CTest passed **38/38**. The
  scene test proves a non-uniformly scaled box contacts a static floor, retains
  its authored scale after sync, preserves an accepted stretched Y capsule,
  and rejects shear, non-uniform ancestors, and ellipsoid-like sphere scale.
- Wii U built and linked `proteus-physics3d-scene` and `proteus-scene-json`.
  PS3 built and linked `proteus-physics3d-scene`; its configured profile has no
  `proteus-scene-json` target because JsonCpp is unavailable. These are
  compile/link checks only, not target execution.

## Bullet hinge joints (2026-12-19)

- Added a Proteus-owned hinge joint handle API to `PhysicsWorld3D` and the
  stable C ABI. Pivots and axes are body-local; axes are normalized after
  finite/nonzero validation. Invalid/same-body references are rejected,
  linked bodies do not collide with one another, explicit destruction rejects
  stale handles, and destroying either body automatically removes its joints.
- Linux Bullet-enabled build passed. CTest passed **38/38**, including the
  simulation test that drives a hinged box and verifies it stays at the
  expected pivot distance, invalid joint cases, explicit teardown, automatic
  teardown, and the C ABI lifecycle test.
- Wii U's `proteus_physics3d_bullet_c_test.elf` linked against the updated
  Bullet adapter; PS3's `proteus_physics3d_bullet_c_test` linked as well. These
  targets were not executed. Scene component/JSON/Inspector authoring remains
  unimplemented.

## Android target ImGui consumer (2026-12-19)

- Built the optional `proteus-imgui-sdl2` Engine target from the pinned Dear
  ImGui 1.91.9b source and installed it into the shared-SDL2 Android overlay.
  The target includes ImGui core, official SDL2 input and SDLRenderer2 drawing
  backends, and Proteus' per-context C API wrapper.
- Configured `tests/console-render` with `PROBE=engine-imgui` against the
  installed Engine package. Android now builds that probe as a shared
  `libmain.so` (SDLActivity's expected native library shape) instead of an
  executable that incorrectly needs a process `main()` entry point. The
  installed consumer linked as an AArch64/API 24 ELF with `DT_NEEDED` on
  `libSDL2.so`; it was not packaged or run.
- Wii, Wii U, and PS3 Engine ImGui compile/link checks were already recorded
  in the console rendering probes. None of these results validate visual
  rendering, font atlas lifetime, controller navigation, or a native GX2/RSX
  ImGui renderer. The current target adapter uses SDLRenderer2.

## Scene-authored Bullet hinge joints (2026-12-19)

- Added `PhysicsHingeJoint3DComponent`, attached to body A and referencing body
  B by serialized Editor UUID. Schema-v1 string properties persist the joint
  kind, target UUID, two body-local pivots, two local axes, and enabled state.
  The JSON loader requires both nodes to have unique IDs and physics bodies,
  and rejects missing/self/non-body targets or zero axes.
- `PhysicsScene3D` resolves UUID references after registering bodies, creates
  the hinge constraint, and retires constraints when the component is disabled
  or removed. Host coverage verifies registration, missing-reference failure,
  and disable cleanup. The Inspector now provides body selection and local
  pivot/axis controls.
- Bullet-enabled Linux Engine CTest passed **38/38**. Workbench GUI rebuilt
  successfully. Wii U rebuilt/linked `proteus-physics3d-scene` and
  `proteus-scene-json`; PS3 rebuilt/linked `proteus-physics3d-scene`. No
  console binaries were run; target joint behavior remains unverified.

## Live Bullet collider resizing (2026-12-19)

- Added shape-checked `resize_box`, `resize_sphere`, and `resize_capsule`
  operations to `PhysicsWorld3D` and the stable C ABI. A resize replaces the
  owned collision shape on the existing rigid body, recalculates local inertia,
  refreshes broadphase bounds, and preserves body motion and attached joints.
- Linux C++ and C ABI tests cover all three shapes, invalid dimensions, stale
  handles, shape mismatches, and resizing a body with an active hinge.
- Built `proteus_physics3d_bullet_test` and
  `proteus_physics3d_bullet_c_test`, then passed focused CTest cases
  `physics3d_bullet_world` and `physics3d_bullet_c_abi` (2/2). Wii U and PS3
  rebuilt the Bullet adapter and linked the C consumer. `PhysicsScene3D` now
  detects Node3D scale changes, resizes colliders on the next step, and keeps
  the same rigid body registration; a scene raycast regression confirms the
  refreshed bounds. The scene test passes. Target runtime was not tested.

## Bullet orthogonal non-uniform ancestors (2026-12-19)

- `PhysicsScene3D` now decomposes positive orthogonal ancestor bases into
  rotation and per-axis scale. Position sync applies the inverse rotation and
  divides each ancestor scale component; local pose synchronization retains
  authored local scale. Non-uniform ancestor scale updates collider bounds.
- Linux scene coverage verifies world collider reach and local position under
  an X-scaled ancestor, and still rejects a rotated child whose composition
  introduces shear. The full Bullet-enabled Linux CTest suite passed **38/38**.
- Wii U and PS3 rebuilt/linked `proteus-physics3d-scene`. These are compile/link
  checks; no console runtime or hardware validation was performed.
- The follow-up cross-profile rebuild compiled `proteus-physics3d-scene` for
  Android arm64, GameCube, and Wii; Wii also rebuilt `proteus-scene-json`.
  The refreshed Bullet C ABI consumer linked for Android arm64, GameCube, Wii,
  Wii U, and PS3. Cross-builds establish compile/link only, never target
  behavior.

## Box2D live fixture resizing (2026-12-19)

- Added type-checked `PhysicsWorld2D::resize_box` and
  `proteus_physics2d_resize_box`. The adapter creates a replacement fixture
  before removing the previous one, retaining the same body, linear velocity,
  density, friction, restitution, sensor flag, and collision filter.
- `PhysicsScene2D` tracks effective scaled half-extents and resizes the fixture
  on the next step after Node2D scale changes. Linux tests verify preserved
  velocity, stale/invalid input handling, changed contact bounds, and the
  scene-driven scale path.
- Linux CTest cases `physics2d_box2d_world`, `physics2d_box2d_c_abi`, and
  `physics2d_scene_sync` passed (3/3); the full Engine suite passed 38/38.
  The Box2D adapter, scene adapter, and C
  consumer compiled/linked for Android arm64, GameCube, Wii, Wii U, and PS3;
  Wii also rebuilt `proteus-scene-json`. No target runtime was performed.

## SDL2 scene UI and media integration test (2026-12-19)

- Extended `scene_display_ui_routing` to draw the bundled PNG through a
  `TextureRect`, retain primary/GamePad button display routing checks, play
  `sound.wav` through SDL's dummy audio driver, reject controller-speaker
  routing with a diagnostic, and check the explicit video-decoder-unavailable
  path. Linux focused CTest passed (1/1), then the complete Engine suite passed
  (38/38).
- Rebuilt `proteus-ui-sdl2` for Wii, Wii U, and PS3. This establishes archive
  compile/link only, not on-device presentation or audio playback. PS3 has no
  SDL2_image or SDL2_ttf target; the libpng fallback now enables PNG image
  loading there, while font nodes remain unavailable. FFmpeg is disabled on
  all three profiles, and MP3 decoder availability is not verified per SDK.
- A dedicated `proteus_ui_image_link_probe` now links the UI and PNG decoder
  into final ELF executables on Wii, Wii U, and PS3. The PS3 installed Engine
  package consumer also links the UI target. That check exposed a dead TTF
  destructor reference when TTF is disabled and missing PS3 SDL2_mixer
  MikMod/Vorbis transitive archives; the destructor is feature-guarded and the
  SDK resolver now attaches those archives. No ELF was run on target.

## PS3 PNG image fallback (2026-12-19)

- The local PS3DEV portlibs provide libpng 1.4 and zlib but no SDL2_image CMake
  target. The Engine now uses its libpng-only decoder when SDL2_image is absent;
  callers still use the same `ProteusImage` C ABI and SDL2 UI texture upload.
- Configured PS3 with `PROTEUS_ENGINE_BUILD_SDL2_TESTS=ON`; the fallback
  `proteus-sdl2-image` archive and `proteus_image_link_probe` C consumer
  compiled/linked with the PS3 SDK. This is not a PS3 executable run.
- Installed the Engine to a temporary prefix and configured the independent
  `engine/tests/consumer` project with the PS3 toolchain in a separate
  workspace. `find_package(ProteusEngine)` discovered SDK libpng 1.4/zlib and
  the image consumer linked successfully. Optional Box2D/Bullet were disabled
  in this package-consumer fixture.
- Forced the fallback on Linux and passed `image_libpng_decode`, checking the
  sample PNG through file and memory APIs, identical RGBA output, invalid
  signatures, and truncated input. The fallback intentionally supports PNG
  only; the complete Linux Engine CTest suite passed 39/39 in this configure.
  JPEG, WebP, and device rendering remain unverified on PS3.
- Restored the normal fetched SDL2_image Linux profile after the fallback
  check; the UI integration test and full Engine suite passed again (38/38).

## Native Wii U GX2 scene UI compile/link slice (2026-12-19)

- Added `Proteus::proteus-ui-gx2`, an optional Wii U adapter that traverses the
  selected primary or GamePad scene subtree and draws Button fills,
  TextureRects with Ignore/Keep/KeepCentered/Cover sizing, and text captions/
  Labels through SDL2_ttf when the target port is present. Applications provide
  prepared GX2 color/textured shader groups and call it inside the matching
  WHBGfx display pass. TV and GamePad caches are retained independently.
- Built `proteus-ui-gx2` and linked `proteus_gx2_ui_link_probe.elf` with
  devkitPPC GCC/G++ 16.2.0 and the Wii U WUT SDK. This is a cross compile/link
  result only; no Wii U or emulator pixels, font output, touch input, or speaker
  audio were exercised. Per-widget GX2 resource usage and synchronous cache
  eviction can be costly for large/dynamic interfaces.
- Installed the Wii U Engine package and built the separate
  `engine/tests/consumer` project with `PROTEUS_CONSUMER_GX2_UI=ON`; the
  consumer object and final executable linked against the installed package.

## Native PS3 RSX scene UI compile/link slice (2026-12-19; initial state)

- Added `Proteus::proteus-ui-rsx`, which traverses the Proteus scene tree and
  submits Button fills and TextureRect quads through the existing RSX pipeline.
  It caches GPU meshes and decoded textures, handles Ignore/Keep/KeepCentered/
  Cover sizing, and uses SDL2_ttf for Label/Button captions only if the target
  package exists. The app owns the live RSX context, pipeline, surface, and
  display lifecycle.
- Reconfigured the existing PS3 Engine build with PS3DEV PPU GCC/G++ 7.2.0,
  built `proteus_rsx_ui_link_probe`, and installed the Engine to a temporary
  prefix. An independent `engine/tests/consumer` configure with
  `PROTEUS_CONSUMER_RSX_UI=ON` then compiled and linked against that installed
  package. The inspected SDK lacks SDL2_ttf, and PS3 image decoding here is
  PNG-only. This is compile/link evidence only; no target execution, RSX
  framebuffer output, text rendering, or controller behavior was tested.
- Repeated the build from a fresh binary directory, built the complete Engine
  before installing, and linked another fresh consumer. CMake reported the
  PS3 SDK's existing minimum-version warning and SDL2's SHARED-to-STATIC
  package warning; neither stopped the build. ZLIB 1.2.13 and PNG 1.4.4 were
  found in the PS3 portlibs.

  ```sh
  cmake -S engine -B build/engine/ps3-rsx-ui-clean -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
    -DPROTEUS_PLATFORM=ps3 -DPROTEUS_SDK_ROOT=/home/topher/bin/ps3dev \
    -DPROTEUS_WORKSPACE="$PWD/build/proteus-workspace-ps3-rsx-clean" \
    -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF \
    -DPROTEUS_ENGINE_ENABLE_GLTF=OFF -DPROTEUS_ENGINE_BUILD_TESTS=OFF \
    -DPROTEUS_ENGINE_BUILD_EXAMPLES=OFF -DPROTEUS_ENGINE_BUILD_SDL2_TESTS=ON \
    -DPROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON -DPROTEUS_ENGINE_BUILD_RSX_RENDERER=ON
  cmake --build build/engine/ps3-rsx-ui-clean --target proteus_rsx_ui_link_probe -j2
  cmake --build build/engine/ps3-rsx-ui-clean -j2
  cmake --install build/engine/ps3-rsx-ui-clean \
    --prefix "$PWD/build/install/ps3-rsx-ui-clean"
  cmake -S engine/tests/consumer -B build/consumer/ps3-rsx-ui-clean -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
    -DPROTEUS_PLATFORM=ps3 -DPROTEUS_SDK_ROOT=/home/topher/bin/ps3dev \
    -DPROTEUS_WORKSPACE="$PWD/build/proteus-workspace-ps3-rsx-clean-consumer" \
    -DProteusEngine_DIR="$PWD/build/install/ps3-rsx-ui-clean/lib/cmake/ProteusEngine" \
    -DPROTEUS_CONSUMER_RSX_UI=ON
  cmake --build build/consumer/ps3-rsx-ui-clean -j2
  ```
- Reconfigured the native Linux Engine after adding the target-gated CMake
  rule, rebuilt affected host UI/test targets, and passed the full Engine suite
  (38/38). The PS3-only source is not part of the Linux target graph.
## PS3 native ImGui RSX adapter (2026-12-19)

- Added `Proteus::proteus-imgui-rsx`: official ImGui SDL2 platform backend
  handles event/time input while Proteus RSX renders ImGui's indexed textured
  command ranges. The adapter uploads the ImGui RGBA font atlas, supports
  registered RGBA textures and per-command scissors, and uses one retained
  mesh per frame. The RSX C ABI now exposes range draws and an independent
  viewport/scissor call; clipping no longer changes viewport coordinates.
- The adapter source and PS3 source/link probe compiled against PS3DEV PPU
  GCC 7.2.0 and SDL2. The full Engine rebuild did not complete in this run, so
  no installed-package consumer result is claimed. No target executable was
  run and no RSX pixels, font atlas, clipping, or controller input were
  visually validated.
- The PS3 SDL2 headers at
  `/home/topher/bin/ps3dev/portlibs/ppu/include/SDL2/SDL_version.h` report
  2.0.13. ImGui's SDLRenderer2 backend requires `SDL_RenderGeometryRaw`,
  introduced after this version. A CMake compile-time capability probe now
  skips `proteus-imgui-sdl2` for this SDK while retaining the native RSX
  backend. This corrects earlier generic SDLRenderer2 availability notes for
  the currently selected PS3 SDK profile.
## Wii U native ImGui GX2 adapter (2026-12-19)

- GX2 exposed only whole-mesh textured
  draws, while ImGui requires multiple texture/scissor commands from one mesh.
  Added a validated `first_index`/`index_count` draw-range entry point and the
  optional `Proteus::proteus-imgui-gx2` target with SDL2 input/time, font-atlas
  upload, registered RGBA textures, and clipped per-command submission.
- With devkitPPC GCC/G++ 16.2.0 and WUT, `proteus_imgui_gx2_link_probe.elf`
  compiled and linked as a static 32-bit big-endian PowerPC ELF. The Wii U
  Engine package installed to `build/install/wiiu-imgui-gx2`; a clean
  `engine/tests/consumer` configure with `PROTEUS_CONSUMER_IMGUI_GX2=ON`
  compiled and linked the independent C consumer against that installed
  package. No executable was run; TV/GamePad output, texture sampling, font
  atlas, clipping, touch events, blending, and memory behavior are unverified.
- Reproducible local commands (with the reviewed ImGui source already present):

  ```sh
  cmake -S engine -B build/engine/wiiu -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
    -DPROTEUS_PLATFORM=wiiu -DPROTEUS_SDK_ROOT=/opt/devkitpro \
    -DPROTEUS_WORKSPACE="$PWD/build/proteus-workspace" \
    -DPROTEUS_ENGINE_IMGUI_SOURCE="$PWD/build/_deps/host-deps-build/imgui-prefix/src/imgui" \
    -DPROTEUS_ENGINE_BUILD_GX2_RENDERER=ON -DPROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON \
    -DPROTEUS_ENGINE_BUILD_SDL2_TESTS=ON
  cmake --build build/engine/wiiu --target proteus_imgui_gx2_link_probe -j2
  cmake --install build/engine/wiiu --prefix "$PWD/build/install/wiiu-imgui-gx2"
  cmake -S engine/tests/consumer -B build/consumer/wiiu-imgui-gx2 -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
    -DPROTEUS_PLATFORM=wiiu -DPROTEUS_SDK_ROOT=/opt/devkitpro \
    -DPROTEUS_WORKSPACE="$PWD/build/proteus-workspace-wiiu-imgui-gx2-consumer" \
    -DProteusEngine_DIR="$PWD/build/install/wiiu-imgui-gx2/lib/cmake/ProteusEngine" \
    -DPROTEUS_CONSUMER_IMGUI_GX2=ON
  cmake --build build/consumer/wiiu-imgui-gx2 -j2
  ```

## Native dependency and SDK Manager integration (2026-12-19)

- Moved the pinned native dependency project from `host-deps/` to
  `dependencies/host/`, renamed its CMake helper and pin file, and added an SDK
  Manager action that previews the host-only bundle before an explicit build.
  The action has not yet been compiled into or exercised through the GUI.
- `cmake -S . -B build/proteus-gui` configured and regenerated successfully;
  this also verified moving the stale dependency build cache to the new source
  path and migrating the installed prefix only when pins/compiler match.
- The root Manager, CLI, and GUI targets then built successfully. The full root
  CTest run reached the Engine suite, where 37 of 38 tests passed; the TCP
  loopback test could not create a socket inside the restricted sandbox. Its
  focused loopback test passed when run outside that restriction, as recorded
  below. The SDK Manager action compiled but was not interactively exercised.
- `git diff --check` and JSON parsing for `recipes/sdk_manifest.json` and
  `recipes/tool_manifest.json` pass.
- Console SDK acquisition and SDL geometry compatibility remain unverified by
  this dependency-manager change. The later networking section records the
  separate Engine work.

## Proteus TCP transport foundation (2026-12-19)

- Replaced the SDL2_net connect-and-close probe with persistent client/listener
  endpoints, raw byte operations, and versioned 16-byte big-endian frames with
  a 1 MiB payload bound. Too-small receive buffers drain the payload to keep the
  TCP stream synchronized.
- Native configure/build of `proteus_network_loopback_test` passed. Its client
  and server exchanged request/reply frames, validated message type and
  sequence, and verified that a too-small output buffer does not desynchronize
  the next frame. `ctest --test-dir build/proteus-gui/engine-native -R
  network_tcp_framing --output-on-failure` passed when run outside the restricted
  sandbox, which blocks socket creation.
- Wii U `devkitPPC` GCC/G++ 16.2.0 with the installed SDL2_net package compiled
  and linked `proteus_net_link_probe.elf`.
- PS3 GCC/G++ 7.2.0 compiled and linked `proteus_net_link_probe` against
  PSL1GHT `libnet.a`, `libsysmodule.a`, and `liblv2.a`. This uses numeric IPv4
  only. Neither target binary was executed; network interface startup,
  authentication, performance, and Wii U-to-PS3 communication remain
  unverified. Wii and GameCube have no SDL2_net package in the inspected SDKs.
- Installed Engine packages under `/tmp/proteus-net-ps3` and
  `/tmp/proteus-net-wiiu`; independent C consumers configured and linked via
  `Proteus::proteus-net` for both targets. PS3 package configuration correctly
  avoids an SDL2_net dependency and carries the PSL1GHT native libraries; Wii U
  resolves the SDK SDL2_net package. Consumer executables were not run.

## NXDK tool and ecosystem review (2026-12-19)

- Inspected the local NXDK checkout at `/home/topher/bin/nxdk`, commit
  `a48ed10ae6e6e5affe090677b62d765a09cada9e` (2023-05-06). The tree was not
  modified or updated.
- `nxdk-link` runs `lld -flavor link` with Xbox executable options;
  `nxdk-lib` delegates to `llvm-lib`; and `nxdk-cmake` calls host `cmake` with
  `share/toolchain-nxdk.cmake`. It is not a separate CMake distribution. The
  host has `llvm-lib`, but neither `lld` nor `ld.lld` is available in PATH or
  the inspected NXDK tree. Upstream documents LLD as a prerequisite.
- The existing Proteus dispatcher remains the appropriate configure entry
  point: it includes the SDK toolchain by absolute path, which sets NXDK's
  compiler wrappers, Xbox link commands, sysroot, libraries, and pkg-config.
  A separate CMake binary is not needed. Later isolated probes extracted LLD
  18.1.3 from its Ubuntu package into `build/host-tools/llvm-lld-18/` and built
  the NXDK C++ runtime in a workspace overlay without touching the installed
  SDK. With that LLD directory on PATH at link time, Proteus compiled and
  linked both a C Xbox executable and a C++ executable using `std::string`.
  A fresh Engine configure/build also produced its scene JSON static library
  with optional glTF disabled. It did not build an SDL application: SDL2 and
  the Engine image, mixer, ttf, network, and raylib target dependencies are
  unavailable in the selected prefix. No Xbox binary was run.
- Recommendation: keep one Proteus SDK inventory backed by provider-specific
  install/update adapters; continue using dkp-pacman for devkitPro-owned
  packages and keep other vendor SDKs in separate roots. A Proteus package
  repository should start with independently licensed portlibs after staged
  install ownership and signing are ready, not redistribute SDK bundles.
  Upstream references: [NXDK README](https://github.com/XboxDev/nxdk#readme),
  [NXDK toolchain](https://github.com/XboxDev/nxdk/blob/master/share/toolchain-nxdk.cmake),
  and [devkitPro pacman](https://github.com/devkitPro/pacman).

## Console SDL2 update and compiler probes (2026-12-19)

- The latest SDL 2.x release available for this probe was SDL 2.32.10. This
  release includes `SDL_RenderGeometry` (introduced in 2.0.18). Wii U's local
  SDK already has 2.32.10; local Wii and GameCube devkitPro packages are
  2.28.5, PS3 headers are 2.0.13, and NXDK headers are 2.0.9. SDL's official
  API documentation is at
  [SDL_RenderGeometry](https://wiki.libsdl.org/SDL2/SDL_RenderGeometry); the
  local package baseline is visible in devkitPro's
  [Wii SDL2 recipe](https://github.com/devkitPro/pacman-packages/blob/master/wii/SDL2/PKGBUILD).
- Downloaded the upstream 2.32.10 source and adapted the devkitPro OGC patch
  in an ignored workspace build probe; the resulting patch is now preserved in
  the repository. The update required reconciling SDL's
  renderer allocation callback ABI, joystick GUID constructor, OGC bootstrap
  registration, and current CMake options. Wii and GameCube SDL2 static
  libraries both compiled with devkitPPC GCC 16.2.0. Each was installed only
  under `build/port-probes/`.
- Independent CMake consumers using those installed package configs compiled
  and linked `SDL_Init`, window/renderer creation, and `SDL_RenderGeometry` for
  Wii (`.elf`) and GameCube (`.elf`). Neither binary was run. These results
  establish compile/link compatibility for that sample, not full SDL behavior,
  hardware support, or upstream acceptance. The checked-in
  `recipes/patches/sdl2-2.32.10-ogc.patch` dry-run applies to pristine 2.32.10
  and recreates the source tree used for the successful builds (excluding
  transient patch reject/backup files and optional CI workflows). The
  portlib manifest now records its archive SHA256 and patch path, and the CLI
  lists the candidate without running it. The Portlibs Manager cannot yet
  execute it as a staged source-build recipe.
- The existing Wii U SDL2 2.32.10 package needs no version bump. An initial
  PS3 configure attempt against the Proteus PSL1GHT toolchain fails in upstream
  SDL's CMake selection with `Threads are needed by many SDL subsystems and
  may not be disabled`; the mainline build does not select a PS3 thread/video
  backend. A separate PSL1GHT port exists in
  [SDL2_PSL1GHT](https://github.com/sergiou87/SDL2_PSL1GHT). Its source is now
  pinned at commit `efbc3a495099647939c1f939331d528c6687d918`. The baseline
  used an obsolete three-argument `rsxInit`; a tracked patch updates it to
  current PS3DEV headers. The patched SDL 2.0.13 static library built and
  installed into the ignored workspace probe. An independent SDL init,
  window/renderer, clear, and present consumer linked with `--no-undefined`
  as a big-endian PPU ELF. It has not run on PS3 and still lacks
  `SDL_RenderGeometry`. Simply swapping the release tarball cannot update the
  installed 2.0.13 library. The same distinction applies to NXDK's 2.0.9 fork;
  its full SDL build remains unverified.
- Follow-up SDL 2.0.18 PS3 trial: official source archive SHA256 is
  `94d40cd73dbfa10bb6eadfbc28f355992bb2d6ef6761ad9d4074eff95ee5711c`.
  `recipes/patches/sdl2-2.0.18-psl1ght.patch` applies to the pristine release
  with `patch -p3` and integrates the pinned PSL1GHT platform drivers. Using
  PS3DEV PPU GCC 7.2.0 with `--host=powerpc64-ps3-elf`, static-only output, and
  haptic/HIDAPI/sensor disabled, SDL compiled and installed into
  `build/port-probes/sdl2-2.0.18-ps3-prefix`. A standalone consumer using
  `SDL_RenderGeometry` links with `--no-undefined` as a big-endian PPU ELF.
  The PSL1GHT renderer now queues flat and textured calls through SDL's
  software triangle rasterizer on the framebuffer surface. Separate untextured
  and textured consumers link with `--no-undefined` as big-endian PPU ELFs.
  Neither binary was executed, so output pixels, blend behavior, and target
  runtime remain unverified. The system SDK remains at 2.0.13. The patch is
  generated from the upstream archive plus pinned drivers; it is not a
  maintained SDL fork.
  The PSL1GHT renderer now retains the current viewport in renderer data across
  separately flushed command queues, then applies clip commands to the
  framebuffer surface. After that fix, the library rebuilt/installed serially
  and a consumer calling clip set, geometry, and reset linked with
  `--no-undefined` as a big-endian PPU ELF. This verifies compile/link only;
  no PS3 binary was executed and pixel-level clip behavior remains unknown.
  SDL's upstream revision-header helper raced under `make -j2`; the complete
  build/install succeeded with `make -j1`, and the serial build emitted no
  compiler warnings or errors.
- Xbox SDL 2.0.18 attempt: grafting NXDK's pinned native drivers into the
  upstream source did not produce a complete library. Build blockers remain in
  generic Win32/NXDK threading and semaphore integration after other Win32
  assumptions were reached. No Xbox 2.0.18 consumer link is claimed. NXDK SDL
  2.0.9 remains the available baseline for the geometry backport below.
- SDL2 2.32.10 PS3 probe: the existing `sdl2-2.0.18-psl1ght.patch` fails
  against the clean 2.32.10 release tree (394 of 885 hunks fail), so it cannot
  serve as a forward-port. A pristine CMake configure with PPU GCC 7.2.0 and
  static-only options stops with `Threads are needed by many SDL subsystems and
  may not be disabled`: upstream SDL has no selected PSL1GHT threading backend.
  The new tracked `sdl2-2.32.10-psl1ght.patch` adds the required PSL1GHT driver,
  thread, timer and configuration integration. It applies cleanly to the
  official archive and recreates the exact source tree used in the probe. The
  patched static library compiled/installed, and an independent C++
  `SDL_RenderGeometry` consumer linked as big-endian PPU ELF. Target execution,
  pixels and hardware input/audio remain unverified.
  A follow-up port now carries those changes as
  `recipes/patches/sdl2-2.32.10-psl1ght.patch`. The patch applies cleanly to a
  fresh extraction of the official archive and recreates the exact source tree
  used for the probe. With explicit PPU SDK include/configuration flags and
  static-only output, SDL 2.32.10 compiled and installed in the ignored probe
  prefix. An independent C++ consumer using `SDL_RenderGeometry` compiled and
  linked as a big-endian PPU ELF. This is compile/link evidence only: no target
  execution, pixel check, audio/input validation, or staged Portlibs Manager
  build has been done. The new manifest entry records the patch and evidence;
  it does not change the installed PS3 SDK SDL2 package.
- SDL2 2.32.10 Vita probe: CMake configure passed with `/opt/vitasdk` and
  `-DVITA=ON -DVIDEO_VITA_PIB=ON`, selecting SDL's native Vita source paths and
  Piglet libraries. The first configure without `-DVITA=ON` selected generic
  dummy drivers and was discarded. The initial static build found that
  `SDL_vitamouse.c` reads `tilt` and `wheel`, fields absent from this SDK's
  `SceHidMouseReport`; `recipes/patches/sdl2-2.32.10-vita-hid-report.patch`
  removes only the unsupported wheel path. The patch applies cleanly to the
  pristine archive. SDL2 then compiled and installed into the ignored probe
  prefix. An independent C++ consumer using `SDL_Init`, window/renderer setup,
  and `SDL_RenderGeometry` linked with `SDL2::SDL2-static` as a statically
  linked ARM EABI5 ELF. No VPK was built and the ELF was not run. The active
  VitaSDK prefix is still the March 2023 version; the current 2026.08 channel
  was not installed because network access is unavailable.
- NXDK host linker follow-up: `nxdk-link` invokes the host command `lld
  -flavor link`; NXDK's official prerequisite guide lists LLD separately from
  Clang. No system LLD is installed, but this workspace has an extracted
  LLD 18.1.3 package at `build/host-tools/llvm-lld-18/root/usr/lib/llvm-18/bin`,
  and Android NDK r30 also supplies `toolchains/llvm/prebuilt/linux-x86_64/bin/lld`.
  With either directory prepended only for the process, a minimal NXDK-compiled
  object linked into a PE32 executable; no SDK files were changed. Retrying
  SDL 2.32.10 with the NDK LLD passed compiler identification and reached SDL's
  CMake checks, which then failed because SDL upstream has no NXDK thread
  backend. No SDL 2.32 Xbox archive or consumer link is claimed. See the
  [NXDK prerequisite guide](https://github.com/XboxDev/nxdk/wiki/Install-the-Prerequisites).
- Proteus Workbench now checks LLD on `PATH` and searches NDK roots supplied
  through the profile/process variables `ANDROID_NDK_ROOT`, `ANDROID_NDK_HOME`,
  `ANDROID_NDK`, `NDK_ROOT`, and `NDK_HOME`. Its subprocess environment passes
  that LLD directory through to nested CMake try-links. A new fixture creates
  fake NXDK/NDK roots and verifies the path received by a real CMake configure.
  The real command
  `PROTEUS_WORKSPACE=$PWD/build/proteus-workspace-xbox-verify-overlay proteus sdk-verify xbox --sdk $PWD/build/host-tools/nxdk-overlay --env ANDROID_NDK_ROOT=/home/topher/bin/android-ndk-r30`
  compiled and linked the Workbench C/C++ probe as PE32. The selected NXDK
  overlay contains `libc++.lib`; running the same check against the raw SDK
  root fails because that C++ runtime archive is missing there. No binary was
  run on Xbox.
- Manager regression checks: native CMake configure passed; `sdk_discovery`
  passed with separate XSDK source/compiler roots and isolated synthetic SDK
  variables. `portlib_repos` passed after its expectations were aligned with
  the current two-patch NXDK geometry recipe and the new Vita recipe.
- VitaSDK update dispatch: a Debug host build compiled `proteus-core`,
  `sdk_update_test`, and `sdk_discovery_test`. CTest passed both tests. The
  fake `bin/vdpm` fixture verified that the selected SDK root is passed as
  `VITASDK`, that the argument is `upgrade`, and that a missing updater is
  rejected. The installed `/opt/vitasdk` was not updated.
- SDL 2.32.10 PS3 recheck (2026-12-20): rebuilt the configured static SDL
  archive serially from `build/port-probes/sdl2-2.32.10/ps3-next-build`, then
  rebuilt the independent C++ consumer from
  `ps3-next-consumer-build3`. Both CMake builds completed. `file` identifies
  the consumer as a statically linked 64-bit MSB PowerPC ELF; the PS3 cross
  `nm` confirms that `libSDL2.a` contains `SDL_RenderGeometry`. This is a
  compile/link artifact check only. It does not establish correct RSX pixels,
  input/audio behavior, packaging, or target execution.
- PSPDEV upstream recheck (2026-12-20): the latest release is `v20261203`;
  the preceding `v20261202` release notes include a PSP SDL2 fix for textured
  `SDL_RenderGeometry()`. This is upstream evidence, not a Proteus build:
  PSPDEV remains absent locally and no PSP SDL2 compile/link was performed.
- Host Workbench/Engine regression suite (2026-12-20): rebuilt the native
  `host-cli` preset, including all registered test executables, then ran the
  full `build/proteus-cli` CTest suite outside the restricted sandbox. All
  18/18 top-level tests passed, including all 38 nested Engine tests. The
  sandboxed run had failed only `network_tcp_framing` because loopback socket
  creation was denied; the same test passed in the unsandboxed suite. These
  are host results and do not change console target or hardware status.
- NXDK SDL 2.0.9 geometry backport: applied
  `recipes/patches/nxdk-sdl2-geometry-backport.patch` after
  `nxdk-sdl2-workspace-output.patch` on commit
  `ac96ebbfa6ea1bfe6f27575f3d8b8a018a0141f8`. It adds the SDL 2.0.18-style
  `SDL_Vertex`, `SDL_RenderGeometry` APIs and a software triangle queue, adapted
  to the older NXDK 2.0.9 config and blend flags. The full SDL Xbox source set
  compiled with NXDK; the isolated static archive was written to
  `build/port-probes/nxdk-sdl2-geometry-prefix/libSDL2.lib`. An independent
  flat/textured geometry consumer compiled and linked as PE32 using LLD 18.1.3.
  No target binary was executed. NXDK emitted its repeated
  `__STDC_NO_THREADS__` builtin-macro warning during compilation, and LLD
  reported its existing `.edata=.rdata` merge warning; both build and link
  completed successfully. A host-configured build of the same patched software
  renderer has a temporary SDL internal-header prelude adjustment for
  `SDL_threadprio.c`; its legacy sensor declaration also emits an enum/int
  mismatch warning. The committed C++ probe at
  `tests/portlib-probes/nxdk_sdl2_clip_geometry.cpp` passes with the SDL dummy
  video driver: flat and textured triangles stay inside the clip and geometry
  draws after clip reset. This validates the shared software rasterizer, not
  Xbox framebuffer output. Xbox driver pixels, blend modes, audio/input, and
  device runtime remain unverified. The SDK install was untouched.
- Xbox compiler probe: Ubuntu's matching LLD 18.1.3 package was extracted into
  `build/host-tools/llvm-lld-18/` (not installed globally) and added to PATH
  for the probe. With the local NXDK 2023 checkout and a workspace-only
  `libc++.lib` overlay built from its existing `hello++` sample, a C-only
  Proteus-dispatched project compiled and linked an Xbox executable. A fresh
  Proteus Engine configure detected the C/C++ toolchain and built its scene
  JSON static library with optional glTF disabled. SDL2, image, mixer, ttf,
  network, and raylib target dependencies are still unavailable in this SDK
  prefix; this is not a complete Engine or SDL application build. No Xbox
  binary was run. The installed NXDK itself was not changed. A clean SDL2
  source archive from local `XboxDev/nxdk-sdl` commit
  `ac96ebbfa6ea1bfe6f27575f3d8b8a018a0141f8` confirms version 2.0.9. Its
  `Makefile.xbox` selects native Xbox audio/video/joystick/software-renderer
  sources but writes the archive into `$NXDK_DIR/lib`. The tracked
  `recipes/patches/nxdk-sdl2-workspace-output.patch` makes that destination
  configurable. With `SDL2_OUTPUT_DIR` pointed into `build/port-probes/`, the
  static archive compiled; an independent init/window/renderer/clear/present
  consumer linked as PE32 using `nxdk-cc` and `nxdk-link`. The source does not
  include `SDL_RenderGeometry`, and no Xbox binary was run. A separate CMake
  configure selected Generic dummy drivers; it is not the Xbox backend path.
- SDL2 2.32.10 NXDK experimental patch: `recipes/patches/sdl2-2.32.10-nxdk-experimental.patch`
  applies to a fresh copy of pristine source. It enables the existing NXDK
  framebuffer video backend and uses adapted SDL 2.0.9 NXDK thread/timer and
  XID/USB joystick sources. The joystick driver compiles against SDL 2.32 after
  adapting the driver registration and rumble ABI and selecting NXDK's external
  USB configuration. The full static archive built with video, XAudio, and
  joystick enabled. An independent consumer initialized all three subsystems,
  conditionally opened joystick 0 and referenced poll/button/axis/rumble APIs,
  opened an audio device, created a software renderer, and called
  `SDL_RenderGeometry`; it linked as PE32 with the NXDK USB archive. No
  executable was run. Pixel output, audio playback, actual controller
  discovery/input/rumble, blending/clipping, and companion SDL libraries remain
  unverified. See patch notes for scope.

  The source-tree configure and archive build used:

  ```sh
  PATH="/home/topher/bin/android-ndk-r30/toolchains/llvm/prebuilt/linux-x86_64/bin:$PATH" \
    cmake -S build/port-probes/sdl2-2.32.10/nxdk-source-clean \
      -B build/port-probes/sdl2-2.32.10/nxdk-core-probe -G Ninja \
      -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
      -DPROTEUS_PLATFORM=xbox -DSDL_JOYSTICK=ON -DSDL_SHARED=OFF \
      -DSDL_STATIC=ON -DSDL_VIDEO=ON -DSDL_AUDIO=ON -DSDL_RENDER=ON \
      -DCMAKE_C_FLAGS='-DSDL_DISABLE_ANALYZE_MACROS -D__XBOX__ -DNXDK'
  PATH="/home/topher/bin/android-ndk-r30/toolchains/llvm/prebuilt/linux-x86_64/bin:$PATH" \
    cmake --build build/port-probes/sdl2-2.32.10/nxdk-core-probe --parallel 8
  PATH="/home/topher/bin/android-ndk-r30/toolchains/llvm/prebuilt/linux-x86_64/bin:$PATH" \
    cmake -S build/port-probes/sdl2-2.32.10/nxdk-consumer \
      -B build/port-probes/sdl2-2.32.10/nxdk-consumer-build -G Ninja \
      -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/Proteus.cmake" \
      -DPROTEUS_PLATFORM=xbox \
      -DCMAKE_C_FLAGS='-DSDL_DISABLE_ANALYZE_MACROS -D__XBOX__ -DNXDK'
  PATH="/home/topher/bin/android-ndk-r30/toolchains/llvm/prebuilt/linux-x86_64/bin:$PATH" \
    cmake --build build/port-probes/sdl2-2.32.10/nxdk-consumer-build --parallel 2
  ```
- SDL3 is a separate API/porting project, not a drop-in SDL2 update. The
  official [SDL3 platform list](https://wiki.libsdl.org/SDL3/README-platforms)
  describes community ports. The independently maintained
  [SDL-xenon](https://github.com/xenosworks/SDL-xenon) project now targets
  Xbox 360 `xsdk` with SDL 3.4.10; this is upstream information, not a Proteus
  build result, and does not replace the SDL2 API. Keep the SDL2 platform
  profiles separately versioned and verified.
- Xbox 360 XSDK dispatcher: added `tests/xbox360_xsdk_toolchain_test.cmake`.
  `cmake --preset host-cli` followed by
  `ctest --test-dir build/proteus-cli -R '^xbox360_xsdk_environment_dispatch$' --output-on-failure`
  passes. A fixture checks that `XSDK_ROOT` selects the source checkout,
  `XSDK_TOOLCHAIN` selects the separate compiler prefix, and the vendor
  `cmake/xsdk.cmake` receives both environment variables. This only verifies
  Proteus dispatcher wiring; no XSDK compiler or Xbox 360 artifact was built.
- SFML is not a suitable common console layer for Proteus: its official
  [support FAQ](https://www.sfml-dev.org/faq/general/) lists desktop and
  Android/iOS targets, and its [build requirements](https://www.sfml-dev.org/faq/build-use/)
  bring a separate C++ multimedia stack. No console build was attempted.
- Next checks: add safe staged recipe execution for the OGC patch; validate
  runtime on real Wii/GameCube hardware; forward-port the PSL1GHT renderer
  before claiming PS3 SDL 2.32; run the NXDK input consumer on an Xbox with
  controllers to validate XID polling and rumble; and assess the SDL2x360 WIP
  sources against XSDK and LibXenon. SDL3 is an optional upstream Xbox 360
  candidate, not a Proteus dependency. SFML remains exploratory.
## RSX render-target feedback protection (2026-12-20)

- The RSX textured draw path now rejects sampling the currently active
  offscreen render target with `PROTEUS_GFX_RSX_INVALID_STATE`, matching the
  GX2 backend's existing feedback-loop guard. Sampling is allowed after ending
  the render pass, where the RSX texture cache is invalidated.
- Added host coverage for the pointer-identity predicate: same view, different
  views, no active view, and no sampled view.
- `c++ -std=c++17 -Wall -Wextra -Werror engine/tests/rsx_matrix_test.cpp -o
  /tmp/proteus-rsx-matrix-test && /tmp/proteus-rsx-matrix-test` passed.
- `cmake --build build/engine/ps3-rsx-ui-clean --target
  proteus_rsx_geometry_link_probe -j2` passed after reconfiguration; RSX source
  and the independent PS3 PPU geometry consumer compiled/linked. Existing SDK
  CMake deprecation and static SDL target warnings remain. No PS3 executable or
  pixels were tested.
- `cmake --build build/engine/wiiu --target
  proteus_gx2_geometry_link_probe -j2` passed. This confirms the existing GX2
  probe still links; it does not test GX2 output.
- A fresh test-enabled Linux Engine configure/build in
  `build/engine/linux-rsx-feedback-verify` succeeded with optional Box2D,
  Bullet, Lua, glTF, OpenGL, and Vulkan disabled. The old
  `build/engine/linux` cache still has a stale Box2D source override, so the new
  verification uses a separate workspace and binary directory.
- The complete fresh build compiled all 91 targets. CTest passed 35/36; the
  initial sandbox run failed only `network_tcp_framing`, which could not create
  a loopback socket. With local socket access enabled for verification, the
  isolated TCP test passed and the full suite passed 36/36:
  `ctest --test-dir build/engine/linux-rsx-feedback-verify --output-on-failure`.
  No external network service was contacted.

## PSPDEV package updater dispatch (2026-12-20)

- `sdk-update` now selects the `psp-pacman` executable from the chosen PSPDEV
  root, supplies `PSPDEV` and prepends that root's `bin` directory to `PATH`,
  then runs `-Syu --noconfirm` through the argument-vector process runner.
  This is an in-release package update; changing the PSPDEV compiler release
  still requires installing and validating a separate prefix.
- Extended `tests/sdk_update_test.cpp` with a fake PSPDEV executable and a
  missing-package-manager rejection case. The existing Vita `vdpm upgrade`
  fixture continues to pass.
- `cmake --build build/proteus-cli --target sdk_update_test -j2` completed and
  `ctest --test-dir build/proteus-cli -R '^sdk_update$' --output-on-failure`
  passed. `cmake --build build/proteus-gui --target proteus-gui -j2` also
  completed, validating the shared Manager core in the GUI target. No real
  PSPDEV or VitaSDK package database was changed.

## VitaSDK legacy updater preflight (2026-12-20)

- The local `/opt/vitasdk/bin/vdpm` is the March 2023 archive downloader, not
  the current signed-channel client. A direct status probe was interpreted as
  a package name and failed when network resolution was unavailable; no SDK
  files were changed.
- `sdk-update` now requires the modern private package-client marker at
  `libexec/vdpm/pacman` (or the Windows bundled Pacman path) before it invokes
  `vdpm upgrade`. A legacy SDK is rejected with a side-by-side bootstrap
  instruction before its updater script runs.
- `ninja -C build/proteus-cli sdk_update_test` completed and
  `ctest --test-dir build/proteus-cli -R '^sdk_update$' --output-on-failure`
  passed (1/1), covering modern Vita dispatch, legacy Vita rejection, and PSP
  package update dispatch. No real SDK package database was modified.

## Vita Engine and SDL2 static consumer link (2026-12-20)

- Configured `engine/` with the Proteus dispatcher, `PROTEUS_PLATFORM=vita`,
  the local `/opt/vitasdk` vendor toolchain, and a fresh build workspace.
  `cmake --build build/engine/vita-audit-20261220b --parallel 2` built all 34
  Engine library steps. A separate sample profile linked the core `proteus_hello`
  executable, `proteus_sdl2_portlib_test`, the image consumer, and the UI
  consumer as static ARM EABI5 ELFs.
- The first image-consumer link exposed missing static JPEG, PNG and WebP
  dependencies because the SDK provides raw archives and `.pc` metadata rather
  than an SDL2_image CMake target. The shared resolver now reads `--static`
  dependencies from target-only pkg-config roots and rewrites VitaSDK's stale
  `/usr/local/vitasdk/arm-vita-eabi` prefix to the detected SDK portlib root.
- The subsequent UI-consumer link exposed `SDL2_mixer.pc` omitting
  `libmodplug`, although `libSDL2_mixer.la` records it. The resolver now adds
  Vita's `libmodplug.a` and `stdc++` to SDL2_mixer's imported target. The UI
  consumer then linked successfully with SDL2_image, SDL2_mixer, SDL2_ttf,
  FreeType and their static dependencies.
- This proves configure, compile, and static consumer link only. No code was
  run on Vita, and no VPK was packaged. The installed SDK remains the legacy
  March 2023 tree; its old `vdpm` cannot use the current signed-channel update
  workflow.

## PS3 SDL2 static consumer link regression (2026-12-20)

- Configured a fresh PS3 Engine profile through the public Proteus dispatcher
  with PS3DEV PPU GCC 7.2.0. The SDL2 portlib check, Proteus libpng image
  consumer, and SDL UI/media consumer compiled and linked as big-endian PPU
  executables.
- The shared target pkg-config fallback exposed an embedded
  `/home/runner/work/ps3dev/...` path in the SDK's SDL2_mixer metadata and
  duplicate `-lSDL2_mixer`/`-lSDL2` flags. The resolver now rewrites that
  prefix to the discovered PS3 portlib root and filters the two duplicate
  archive flags because the imported targets already link those archives.
- The final PS3 mixer consumer link contains only local PS3 portlib paths for
  SDL2 and MikMod/Vorbis dependencies. This is link evidence only; no PPU ELF
  was run and no media playback or RSX output was observed.
- After adding the PS3 path rewrite and duplicate archive filtering, the Vita
  `proteus_ui_image_link_probe` and SDL2 portlib check were reconfigured and
  relinked successfully, confirming the shared change preserves the Vita
  consumer path.

## Wii U SDL2 companion config regression (2026-12-20)

- Configured a fresh Wii U Engine profile with devkitPPC GCC 16.2.0, SDL2
  2.32.10, `PROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON`,
  `PROTEUS_ENGINE_BUILD_GX2_RENDERER=ON`, and
  `PROTEUS_ENGINE_BUILD_SDL2_TESTS=ON`.
- `cmake --build build/engine/wiiu-sdl2-deps-20261220 --target
  proteus_sdl2_portlib_test proteus_ui_image_link_probe
  proteus_gx2_geometry_link_probe --parallel 2` completed. The SDL2 test,
  combined UI/image consumer, and GX2 geometry consumer linked as Wii U ELFs.
- The SDK's SDL2_image and SDL2_net CMake configs were used directly. Their
  notices that SHARED targets are converted to STATIC are expected for this
  target; the new pkg-config fallback did not replace those config targets.
  No Wii U executable was run and no rendered pixels or media playback were
  observed.

## NXDK SDL2 2.32.10 Proteus Engine integration compile (2026-12-20)

- Configured a fresh Engine build through `cmake/toolchains/Proteus.cmake`
  using the local NXDK C++ runtime overlay and a workspace-staged SDL2 2.32.10
  prefix. The source-built SDL port and Engine workspace are both under
  `build/`; the NXDK install was not modified.
- The first configure exposed that NXDK's Clang defines `_MSC_VER`, causing
  SDL headers to include unavailable `<sal.h>`. `FindSDL2.cmake` now propagates
  `SDL_DISABLE_ANALYZE_MACROS` to SDL imported targets for original Xbox.
- `proteus_sdl2_portlib_test` linked as PE32 `.exe`; `proteus-gfx-sdl2` and
  `proteus-ui-sdl2` compiled as NXDK static libraries. A full default Engine
  build then compiled the SDL runtime, filesystem/threading bridges, geometry
  renderer, graphics C ABI facade, UI, and raylib SDL bridge. The facade and
  renderer's allocation-failure catches are conditional on C++ exception
  support because NXDK compiles with exceptions disabled. The core `proteus_hello`
  sample linked as PE32 `.exe`; it is a core smoke sample, not an SDL-rendering
  demo. `file` identified both the sample and SDL2 portlib consumer as PE32.
- The build has no SDL2_image, SDL2_mixer, SDL2_ttf, SDL2_net, or JSON target
  package. Xbox execution, display output, controller input, audio, and
  packaging are not verified. Compilation emitted NXDK/SDL `alloca` and
  compiler-macro warnings, but the full default build exited successfully.

### NXDK SDL2 2.32.10 condition-variable follow-up (2026-12-20)

- Applied `recipes/patches/sdl2-2.32.10-nxdk-cond-dispatch.patch` after the
  experimental NXDK SDL patch to expose SDL's generic condition-variable
  implementation through the public SDL API and avoid the unavailable
  `GlobalMemoryStatusEx` call.
- Rebuilt the full SDL2 static archive from patched 2.32.10 source with NXDK
  video, XAudio, and XID joystick selected. The build completed; warnings
  included NXDK's `alloca` macro redefinition and SDK-header documentation
  warnings. `llvm-nm` showed definitions for SDL_CreateCond,
  SDL_DestroyCond, SDL_CondWait, SDL_CondWaitTimeout, SDL_CondSignal, and
  SDL_CondBroadcast.
- Staged the archive in the Proteus-generated Xbox workspace overlay and
  linked `proteus_threading_link_probe.exe` successfully with NXDK LLD. This
  resolves the prior missing-condition-symbol link failure. The probe was not
  executed; thread scheduling, controller I/O, audio, renderer pixels,
  packaging, and physical Xbox behavior are still unverified. No NXDK files
  were modified.
- In the first full-build retry, the SDL2 consumer and threading probe linked,
  but the build then failed in `proteus_scene_component_test`
  because `Node::get_component<T>()` uses `dynamic_cast` and NXDK has no
  `___RTDynamicCast`. This is separate from the SDL condition-variable issue;
  the RTTI-free runtime node dispatch work does not yet cover arbitrary
  user-defined component queries. The next subsection records the fix and
  subsequent successful full compile/link build.

### NXDK full-build follow-up: RTTI-free component lookup (2026-12-20)

- `Node::add_component<T>()` now records an inline per-type token; mutable and
  const `get_component<T>()` use that token and `static_cast` instead of
  `dynamic_cast`. Lookup by the base `Component` still returns the first
  attached component. Derived component base-class queries beyond `Component`
  require explicit relationship metadata and are not currently supported.
- The native Linux `proteus_scene_component_test` rebuilt and
  `scene_component_lifecycle` passed (1/1) in the dependency-light
  `build/engine/components-host` profile.
- Rebuilt the NXDK `proteus_scene_component_test.exe`,
  `proteus_scene_json_link_probe.exe`, and `proteus_threading_link_probe.exe`
  using NDK r30's LLD on `PATH`; all linked. Retried the complete build in
  `build/engine/xbox-sdl232-engine-20261220`; all remaining targets completed,
  including `proteus_hello.exe`. This is a complete compile/link build for the
  configured profile, not an Xbox runtime, renderer, audio, input, or packaging
  test. No executable was run on hardware.
- The PS3 `proteus_scene_component_test` and `proteus_scene_json_link_probe`
  also rebuilt and linked as PPU targets. No PS3 executable was run.
- The Wii U `proteus-scene-json` target rebuilt after CMake selected the
  installed devkitPro SDL2/JsonCpp packages and GX2 renderer. This is a static
  library build only; the tests-disabled Wii U profile does not contain a
  component test executable or consumer link probe.

## Proteus graphics C facade SDL2 smoke consumer (2026-12-20)

- Extended `proteus_sdl2_portlib_test` to create a `ProteusGfxDevice` around
  its SDL software renderer, query capabilities, decode an embedded BMP through
  SDL2, create/update an RGBA8 texture, submit colored and textured indexed 2D
  triangles, create/draw/destroy a textured mesh, and present through the
  stable C facade. The consumer links through `proteus-gfx` rather than the
  SDL-specific leaf.
- On Linux, built the test against pinned host SDL2 2.32.0 and ran with SDL's
  dummy video/audio drivers plus all three `--require-*` flags. Version,
  timer/events, audio-device open and PCM queue, video/window, renderer clear,
  BMP decode, C facade texture create/update, colored/textured geometry, mesh and present all
  passed: 10 passed, 0 skipped, 0 failed. This checks upload/draw APIs with
  generated pixels and SDL's BMP decoder; PNG/JPEG through SDL2_image are not
  covered. The dummy backend accepts the PCM buffer but does not establish
  audible hardware output.
- Reconfigured and linked the same consumer for NXDK against SDL2 2.32.10; it
  produced PE32 `proteus_sdl2_portlib_test.exe` with the `proteus-gfx` facade
  and `proteus-gfx-sdl2` renderer in its link graph, including texture upload,
  textured geometry and SDL audio queue calls. This Xbox artifact was not
  executed, so actual triangle pixels and audible output remain unobserved on
  NXDK.
- Reconfigured and linked the same facade consumer on three more SDK profiles:
  PS3DEV PPU GCC 7.2 with the separate workspace SDL2 2.32.10 install, Wii U
  devkitPPC GCC 16.2 with SDK SDL2 2.32.10, and VitaSDK GCC with SDL2 2.26.3.
  The resulting artifacts are, respectively, a statically linked 64-bit
  big-endian PPU ELF, a 32-bit big-endian PowerPC ELF, and a 32-bit ARM EABI5
  ELF. PS3's default installed SDK SDL2 is still 2.0.13; the SDL2 2.32.10 test
  explicitly used the workspace prefix. None of these target binaries was run.
- Rebuilt the revised consumer on all four console profiles above after adding
  SDL BMP decode and texture-update calls; all continued to compile/link. This
  proves SDL2 core BMP and facade paths are present in those link graphs, not
  that the console decoder or renderer ran successfully.

## Xbox 360 XSDK packaging hook and native example regression (2026-12-20)

- Added an XSDK-profile-only call to upstream `xsdk_add_xex()` in the Engine
  hello example, with title metadata. LibXenon builds do not enter this branch.
- Configured and built the same example natively on Linux; the normal sample
  still links. This checks the unchanged host path only. The XSDK branch,
  vendor link rule, XEX packaging, and console launch await an XSDK checkout,
  compiler, and RGH/JTAG runtime.
- The existing `build/engine/linux` directory could not regenerate during a
  separate renderer check because its cached Box2D source directory is absent;
  a fresh isolated native example build succeeded.

## Xbox 360 SDL compatibility route research (2026-12-20)

- Rechecked PSPDEV and VitaSDK install/update sources. PSPDEV's latest
  published release is `v20261203`; its preceding `v20261202` release notes
  include an SDL2 PSP renderer fix for textured `SDL_RenderGeometry`. The
  SDK's package repository documents `psp-pacman -Syu`; PSPDEV remains absent
  locally, so this is upstream information only.
- VitaSDK's current documented release channel is `2026.08`; the official
  release manager uses signed package channels, `vdpm status`, `vdpm upgrade`
  for in-release package updates, and explicit `vdpm refresh <series>` for a
  release change. The local 2023 install remains a legacy archive-based tree;
  no SDK installation was changed.
- XSDK's SDL-xenon is SDL3, and upstream `libsdl-org/sdl2-compat` provides the
  SDL2 API on SDL3. An external XSDK game port reports a static compatibility
  link using a patched SDL3 symbol table and a link-only XEX probe. This gives
  Proteus a concrete XSDK adapter experiment distinct from native SDL2 2.32.x
  and LibXenon, but Proteus has not fetched, built, or validated it.
- References: [PSPDEV v20261203 release](https://github.com/pspdev/pspdev/releases),
  [PSP package update instructions](https://github.com/pspdev/psp-packages),
  [VitaSDK migration guide](https://vitasdk.org/migration/),
  [SDL2 compatibility layer](https://github.com/libsdl-org/sdl2-compat), and
  [external XSDK SDL2-compat link report](https://github.com/Matherzinho/Zelda-Ocarina-of-Time-HD---Xbox-360/blob/main/docs/STATUS.md).

## PS3 RSX-enabled Engine rebuild (2026-12-20)

- Rebuilt `build/engine/ps3` through its existing Proteus PS3DEV/PSL1GHT
  profile with `PROTEUS_ENGINE_BUILD_RSX_RENDERER=ON`. CMake selected the
  SDK's `/home/topher/bin/ps3dev/portlibs/ppu` prefix and reported the
  experimental PS3 RSX geometry renderer enabled.
- The 16-step build recompiled and linked `proteus-gfx-rsx` and
  `proteus-ui-rsx`, then linked `proteus_rsx_geometry_link_probe`,
  `proteus_rsx_ui_link_probe`, the SDL2 portlib consumer, and the UI/image
  consumer. `file` identifies the RSX geometry and UI probes as statically
  linked 64-bit big-endian PPU ELFs.
- The profile reports runtime scene JSON unavailable (JsonCpp missing),
  SDL2_ttf unavailable, and raylib unavailable; image loading uses the libpng
  fallback. SDL's SDK config warns that its shared target is converted to
  static. These dependencies were not installed or modified.
- This confirms configure, compile, and link only. No probe was executed on a
  PS3, so RSX pixels, synchronization behavior, input, and package output are
  not validated by this rebuild.


## SDL2 geometry pixel conformance additions (2026-12-20)

- Expanded `engine/tests/gfx_sdl2_test.cpp` with software-renderer pixel
  assertions for texture and vertex RGB modulation, texture plus vertex alpha
  blending over a known destination, and `SDL_RenderSetClipRect` behavior for
  indexed geometry. Existing checks cover basic textured geometry, invalid
  indices/counts, near-plane clipping, fully clipped geometry, and painter
  ordering.
- Configured a fresh native Linux Engine build with GCC 13.3.0 and pinned host
  dependencies in `build/engine/linux-sdl2-geometry-conformance2`, built
  `proteus_gfx_sdl2_test`, and ran
  `ctest --test-dir build/engine/linux-sdl2-geometry-conformance2 -R
  '^gfx_sdl2_geometry$' --output-on-failure`. The test passed (1/1) under SDL's
  dummy video driver.
- This validates SDL's Linux software renderer only. It does not establish
  pixel equivalence for NXDK, PS3, Wii, Wii U, or native GX/GX2/RSX backends.

## Native Engine regression after SDL geometry conformance update (2026-12-20)

- Configured a fresh Linux Engine build with GCC 13.3.0, the pinned SDL2
  2.32.0 dependency prefix, Engine tests enabled, SDL pixel tests enabled, and
  optional OpenGL/Vulkan/glTF/physics/Lua modules disabled for this focused
  baseline. `cmake --build
  build/engine/linux-sdl2-geometry-conformance2 --parallel 2` completed all 93
  build steps.
- The first sandboxed CTest run passed 35/36; `network_tcp_framing` could not
  create its loopback socket because sandbox networking was denied. Re-running
  the same suite with loopback access passed all 36/36, including
  `gfx_sdl2_geometry`, `gfx_portable_facade`, SDL input, scene/UI, threading,
  filesystem, and GX2 shader contract tests.
- This is a native Linux regression result. Cross-console pixel output and
  console execution remain unverified.

## Cross-target runtime scene JSON consumer links (2026-12-20)

- Added `proteus_scene_json_link_probe` to Engine cross-test builds when
  `PROTEUS_ENGINE_BUILD_TESTS=ON` and `proteus-scene-json` is available. It
  compiles a schema-v1 `Node` document through the public
  `proteus::load_scene_json` API and links the target JSON implementation. CTest
  does not run this executable during a cross build.
- GameCube, Wii, and Wii U profiles resolved JsonCpp from devkitPro target
  portlibs and linked the probe as 32-bit big-endian PowerPC ELFs. These
  profiles do not execute the parser on hardware.
- PS3 has no JsonCpp package in its selected PPU prefix. With
  `PROTEUS_JSONCPP_SOURCE_DIR` set to the pinned JsonCpp 1.9.6 source already
  cached under `build/_deps`, the Engine compiled the reader/value/writer
  sources and `json_loader.cpp`, using the existing PS3 compatibility header,
  and linked the independent probe plus RSX geometry probe as 64-bit big-endian
  PPU ELFs. No target binary was run and no vendor SDK files were modified.
- Reproduction from this checkout (after the corresponding SDK profile is
  configured and `PROTEUS_ENGINE_BUILD_TESTS=ON`):

  ```sh
  cmake -S engine -B build/engine/ps3 \
    -DPROTEUS_JSONCPP_SOURCE_DIR="$PWD/build/_deps/host-deps-build/jsoncpp-prefix/src/jsoncpp" \
    -DPROTEUS_ENGINE_BUILD_TESTS=ON
  cmake --build build/engine/ps3 --target proteus-scene-json proteus_scene_json_link_probe --parallel 2
  cmake --build build/engine/gamecube --target proteus_scene_json_link_probe --parallel 2
  cmake --build build/engine/wii --target proteus_scene_json_link_probe --parallel 2
  cmake --build build/engine/wiiu --target proteus_scene_json_link_probe --parallel 2
  ```


## Android arm64 scene JSON consumer link (2026-12-20)

- Rebuilt the Engine's cross-build `proteus_scene_json_link_probe` with the
  local Android NDK r30, `ANDROID_ABI=arm64-v8a`, and the pinned JsonCpp 1.9.6
  source checkout. JsonCpp and `json_loader.cpp` compiled into the target
  Engine archive, and the consumer linked as an AArch64 PIE ELF using
  `/system/bin/linker64`.
- `file build/engine/android-arm64/proteus_scene_json_link_probe` confirmed the
  target architecture and dynamic ELF format. This is a native executable
  link only; no APK was assembled and no device/emulator parsed the scene.


## Vita scene JSON consumer link (2026-12-20)

- Rebuilt `proteus_scene_json_link_probe` in the existing VitaSDK profile.
  CMake discovered `/opt/vitasdk/arm-vita-eabi/lib/cmake/jsoncpp` and enabled
  the bounded Engine JSON target from the SDK package; the independent public
  API consumer linked as a static ARM EABI5 ELF.
- This did not modify the legacy VitaSDK installation or run the executable on
  a Vita. Package discovery and static link do not prove runtime parsing or
  VPK packaging.

## NXDK scene JSON no-exception probe (2026-12-20)

- Refactored `json_loader.cpp` validation to return errors through the existing
  `error` string instead of throwing C++ exceptions. The native Linux
  `scene_json_runtime_load` test passes after this change.
- JsonCpp 1.9.6 also supports `JSON_USE_EXCEPTION=0`; the Xbox profile now
  enables that mode for the source-built library and propagates it to API
  consumers. NXDK compiled `json_reader.cpp`, `json_value.cpp`,
  `json_writer.cpp`, and `json_loader.cpp` into a static archive.
- The independent NXDK scene JSON consumer still fails to link because the
  existing Proteus scene hierarchy uses `dynamic_cast`, which references
  `___RTDynamicCast`; that symbol is not present in the selected NXDK runtime.
  This is compile-only evidence for the JSON archive, not a linked JSON feature
  or Xbox runtime support. Next step: add an RTTI-free node type dispatch (or
  an available NXDK RTTI runtime) across the scene hierarchy before retrying.
- After the refactor, the existing PS3 scene JSON consumer probe rebuilt and
  linked successfully again as a PPU ELF. This confirms the change preserves
  the PS3 compile/link path; it is still not a runtime parse test.

## NXDK RTTI-free scene and Variant consumer links (2026-12-20)

- Added explicit built-in `NodeType` ancestry tags and `node_cast` helpers;
  scene traversal, SDL/GX2/RSX UI traversal, glTF scene rendering, and JSON
  loading no longer use `dynamic_cast` for built-in node classes.
- Replaced `Variant` holder RTTI checks with per-C++-type tokens, preserving the
  existing `Variant::Type` values while distinguishing `int` from `int64_t`.
- Replaced `Node::get_component<T>()`'s `dynamic_cast` with a registered
  concrete-type token assigned by `add_component<T>()`. Queries for the base
  `Component` type still return the first attached component. Queries for
  derived component base classes beyond `Component` now require an explicit
  type relationship mechanism; exact concrete-type lookup is supported without
  RTTI.
- Native `engine_types` and `scene_json_runtime_load` tests pass. The desktop
  SDL UI library compiles, and PS3's scene JSON consumer links as a PPU ELF.
- A clean NXDK build linked `proteus_engine_types_test.exe`, the complete
  Engine's SDL2 UI library, and `proteus_scene_json_link_probe.exe` (PE32).
  The JSON probe was not executed on Xbox.
- After replacing the NXDK SDL2 archive with the patched 2.32.10 build,
  `proteus_threading_link_probe.exe` also links. The `proteus_scene_component_test`
  target compiled and linked after the component lookup change. Neither target
  executable has been run on Xbox.
- A clean native Linux profile with optional Box2D, Bullet, glTF, OpenGL, and
  Vulkan disabled built `proteus_scene_component_test`; CTest passed
  `scene_component_lifecycle` (1/1).

## Dynamic RGBA8 updates for GX2 and RSX (2026-12-20)

Added synchronous full-image update calls for owned GX2 and RSX textures. Both
require the existing texture dimensions and accept a row-pitched RGBA8 source.
GX2 drains queued draws before copying and invalidates the CPU texture cache
afterward. RSX waits for preceding use in the supplied context and converts
RGBA bytes to the adapter's A8R8G8B8 word layout. Borrowed render-target views
are rejected. These calls are full texture replacements, not partial-region
updates, and can stall while waiting for GPU work.

- Host CTest `gfx_texture_upload_rows` verifies padded source rows, row copies,
  invalid source arguments, and RGBA-to-ARGB conversion.
- Wii U GX2 and PS3 RSX backend/link probes reference the new C ABI. SDK builds
  establish compile/link compatibility only; neither texture updates nor
  dynamic video frames were run on hardware or an emulator.
- `cmake --build build/engine/components-host --target
  proteus_texture_upload_test --parallel 2` and CTest filter
  `^gfx_texture_upload_rows$` passed (1/1).
- `cmake --build build/engine/wiiu-sdl2-deps-20261220 --target
  proteus-gfx-gx2 proteus_gx2_geometry_link_probe --parallel 2` rebuilt the
  GX2 archive and linked the Wii U probe ELF with devkitPPC 16.2.0.
- `cmake --build build/engine/ps3 --target proteus-gfx-rsx
  proteus_rsx_geometry_link_probe --parallel 2` rebuilt the RSX archive and
  linked the PPU probe using the local PS3DEV/PSL1GHT toolchain. This does not
  establish correct PS3 cache or RSX texture behavior at runtime.

## SDL_RenderGeometry minimum-version gate (2026-12-20)

Corrected the target ImGui SDLRenderer2 configure check from SDL 2.0.17 to
2.0.18. Both `SDL_RenderGeometry` and `SDL_RenderGeometryRaw` are documented as
available starting in SDL 2.0.18, so a 2.0.17 package must not enable a backend
that compiles against those declarations.

- Reconfigured the PS3 ImGui profile against its SDK SDL 2.0.13 package after
  clearing the cached check. The probe failed and CMake skipped
  `proteus-imgui-sdl2`, while retaining the independent RSX ImGui renderer.
- Reproduction uses the existing PS3 ImGui build directory and local source
  prefixes:

  ```sh
  cmake -S engine -B build/engine/ps3-imgui-rsx \
    -U PROTEUS_ENGINE_SDL2_HAS_RENDER_GEOMETRY \
    -DPROTEUS_ENGINE_BUILD_TESTS=OFF
  cmake -S engine -B build/engine/ps3-imgui-rsx \
    -U PROTEUS_ENGINE_SDL2_HAS_RENDER_GEOMETRY \
    -DSDL2_DIR="$PWD/build/port-probes/sdl2-2.32.10/ps3-next-install/lib/cmake/SDL2" \
    -DPROTEUS_ENGINE_BUILD_TESTS=OFF
  ```
- Reconfigured the same PS3 profile against the separately staged SDL 2.32.10
  package. The geometry version probe passed. A follow-up
  `proteus-imgui-sdl2` target build was interrupted after starting compilation,
  so this turn records configure validation only; the existing SDL 2.32.10
  archive and consumer link evidence remains in the preceding SDL port record.
- SDL API version: [SDL_RenderGeometry](https://wiki.libsdl.org/SDL2/SDL_RenderGeometry)
  and [SDL_RenderGeometryRaw](https://wiki.libsdl.org/SDL2/SDL_RenderGeometryRaw).

## SDL2 2.32 console input/audio consumer link (2026-12-20)

Extended `engine/tests/sdl2_portlib_test.c` to reference joystick subsystem
initialization, enumeration, open/update, axis/button reads, and the rumble API.
At runtime, missing controllers are reported as a skip; the zero-amplitude,
zero-duration rumble call is issued only after a controller has opened. This
checks the API path without claiming physical vibration behavior.

- PS3 profile used the workspace-built SDL 2.32.10 package from
  `build/port-probes/sdl2-2.32.10/ps3-next-install` and rebuilt
  `proteus_sdl2_portlib_test` as a statically linked big-endian PPU ELF.
  The SDL archive was configured with video, audio, joystick, and threads on;
  its archive contains the PSL1GHT audio and joystick implementation objects.
- NXDK profile rebuilt the same consumer against workspace SDL 2.32.10 and
  linked `proteus_sdl2_portlib_test.exe` as PE32 using NDK LLD 18.1.3 on PATH.
  The SDL archive contains the Xbox video, XAudio, and XID joystick objects.
- Rebuilt the native Linux consumer and ran it with SDL dummy video/audio
  drivers: 11 checks passed, one joystick-device check skipped because no
  controller is attached, and zero failed. Dummy-driver audio acceptance is
  not audible-output evidence.
- No PS3 or Xbox executable was run. This is API compile/link evidence only;
  audio, controller enumeration, axis/button values, rumble, and display output
  remain unverified on target.

## Clean SDL2 2.32.10 PS3 and NXDK rebuild recheck (2026-12-20)

- Clean-rebuilt `build/port-probes/sdl2-2.32.10/ps3-next-build` with the
  installed PS3DEV PPU GCC 7.2.0 using
  `cmake --build build/port-probes/sdl2-2.32.10/ps3-next-build --clean-first
  --target SDL2-static --parallel 1`. All 100% of the static archive built.
  The initial clean build exposed integer pointer-type warnings in SDL's
  string scanner; a tracked patch follow-up now makes those helper pointer
  types use SDL's `Sint64`/`Uint64` aliases consistently, and the affected
  object rebuilt without those warnings. The build still emits warnings in
  SDL's signed joystick loop, PSL1GHT C90 declaration ordering, and vendor
  pthread macros; it is not warning-clean.
- Rebuilt `SDL2main`, installed the refreshed archives into the workspace
  `ps3-next-install` prefix, and clean-rebuilt the independent Proteus
  `proteus_sdl2_portlib_test` with
  `cmake --build build/engine/ps3-sdl232-facade-verify-20261220 --clean-first
  --target proteus_sdl2_portlib_test --parallel 1`. The final result is a
  statically linked, big-endian PowerPC64 ELF. No PS3 executable was run.
- Clean-rebuilt the patched SDL2 2.32.10 NXDK archive from the tracked
  experimental patch sequence using
  `PATH="/home/topher/bin/android-ndk-r30/toolchains/llvm/prebuilt/linux-x86_64/bin:$PATH"
  cmake --build build/port-probes/sdl2-2.32.10/nxdk-core-probe
  --clean-first --parallel 2`: 233/233 Ninja steps completed and produced
  `libSDL2.lib`. Rebuilt the independent geometry/audio/input consumer with
  `PATH="/home/topher/bin/android-ndk-r30/toolchains/llvm/prebuilt/linux-x86_64/bin:$PATH"
  cmake --build build/port-probes/sdl2-2.32.10/nxdk-consumer-build
  --clean-first --parallel 2`; LLD produced a PE32 `.exe`. LLD reports that
  compiler `-D` flags reach its link command and are ignored, plus an `.edata`
  merge warning. The link succeeds. NXDK emits repeated `alloca`/thread macro and vendor
  documentation warnings, plus legacy Xbox driver C90/unused-variable
  warnings. Neither Xbox executable was run.
- Added `recipes/patches/sdl2-2.32.10-psl1ght-abi.patch` after the main PS3
  port patch. It aligns the PSL1GHT `OpenDevice`, audio bootstrap return type,
  and video `create` callback with SDL 2.32's internal ABI, and corrects
  integer parser pointer types for the PPU's `long`-based 64-bit typedefs. The ordered patch
  sequence applied cleanly to pristine SDL 2.32.10; refreshed driver objects
  compiled, and the prior incompatible callback-pointer warnings disappeared.
  The PS3 SDK's runtime audio and framebuffer behavior remain unverified.

## Xbox 360 SDK availability audit (2026-12-20)

Checked the current process environment, common local prefixes, and executable
search path for both Xbox 360 SDK families. `xenon-gcc`, `xenon-g++`,
`powerpc-xsdk-elf-gcc`, and `powerpc-xsdk-elf-g++` are not installed or
discoverable; `DEVKITXENON`, `XENON_ROOT`, `XSDK_ROOT`, and `XSDK_TOOLCHAIN` are
unset. No local LibXenon/XSDK source or compiler prefix was found under the
checked `/home/topher/bin` and `/opt` locations. Therefore this turn did not
configure, compile, link, package, or run an Xbox 360 target. The recipe and
toolchain fixtures remain discovery/install-planning evidence only.

## Xbox 360 XSDK recipe and bundled-prefix dispatch (2026-12-20)

- Updated the XSDK source recipe to the reviewed upstream commit
  `9e6de98f6b5d737bce0fecd2864edae94bdd2637`. The plan-only command printed
  the clone/checkout, toolchain build, SDK build, and staging commands; it did
  not clone the repository or execute upstream scripts.
- Added compiler discovery for a bundled `<XSDK_ROOT>/toolchain` prefix while
  preserving explicit `XSDK_TOOLCHAIN`. The CMake fixture passed for both
  separate-root and bundled-root forms. `sdk_discovery`, `sdk_update`, and
  `xbox360_xsdk_environment_dispatch` passed (3/3).
- SDK updates for Xbox 360 XSDK and LibXenon now reject generic in-place Git
  pulls because compiler and target libraries must be rebuilt together. The
  update fixture verifies the refusal.
- These checks are host-side recipe and dispatch tests only. The SDK recipe
  was not run; no XSDK compiler, Xbox 360 application, XEX package, emulator,
  or hardware result is claimed. SDL2 2.32.x for Xbox 360 remains unbuilt.

## Xbox 360 SDK and SDL2 source audit (2026-12-20)

- Added a platform comparison for LibXenon, open XSDK, and OXDK with a
  user-supplied Microsoft XDK. These use distinct compiler ABIs, runtimes, and
  ELF/XELL or XEX/XEX2 packaging; none is treated as a drop-in for another.
- Research found `Wolf3s/SDL2x360`, a work-in-progress Xbox 360 SDL2 port based
  on RXDK SDL2 sources. Its repository lists image, mixer, net, and ttf
  components, while also listing mixer improvements and real-hardware crashes
  as TODOs. The repository page does not expose a root license file or enough
  evidence to pin an SDL version/build. It was not fetched or executed.
- OXDK upstream documents Xenon-ABI-patched Clang/LLD and Xbox 360 XEX2
  builds, but requires a user-supplied Microsoft XDK. No proprietary SDK data
  may be acquired or redistributed by Proteus. OXDK remains an optional adapter
  investigation and has no Proteus integration yet.
- Local environment recheck: `DEVKITXENON`, `XENON_ROOT`, `XSDK_ROOT`,
  `XSDK_TOOLCHAIN`, `XDK_DIR`, and `OXDK_DIR` were unset; expected common
  install directories checked for LibXenon, XSDK, and XDK were absent.
- Evidence references: [SDL2x360](https://github.com/Wolf3s/SDL2x360),
  [OXDK](https://github.com/Horrible-Dev/OXDK),
  [OXDK Xbox 360 setup](https://github.com/Horrible-Dev/OXDK/blob/main/docs/xbox360.md),
  [XSDK](https://github.com/xenosworks/xsdk), and the
  [SDL_RenderGeometry API](https://wiki.libsdl.org/SDL2/SDL_RenderGeometry).
  These upstream documents do not establish Proteus build or runtime support.

### SDL2x360 source metadata follow-up

- Read the public GitHub tree and source metadata without cloning or executing
  it. At upstream `main` commit
  `c559fbe96ab5a986471fac8eca9fdc51b677bd83` (2026-12-18),
  `SDL2x360/include/SDL_version.h` identifies SDL 2.32.10. The Visual Studio
  project targets the Xbox 360 platform. Its README says the current work is
  based on Team Resurgent RXDK-SDL2x and lists migration to RXDK-360 as TODO.
- The repository root contains no license file. Do not consume the project as
  a dependency or adapt its platform code until its license/provenance is
  confirmed. Version metadata is not compile evidence.
- RXDK-360 is a distinct, currently Windows/Visual Studio workflow requiring
  the user's own XDK; OXDK is the Unix-host alternative with user-supplied XDK
  content. Neither is an open, redistributable SDK. No local XDK was present.
- References: [pinned SDL2x360 commit](https://github.com/Wolf3s/SDL2x360/commit/c559fbe96ab5a986471fac8eca9fdc51b677bd83),
  [SDL version header](https://github.com/Wolf3s/SDL2x360/blob/c559fbe96ab5a986471fac8eca9fdc51b677bd83/SDL2x360/include/SDL_version.h),
  [RXDK-360](https://github.com/Team-Resurgent/RXDK360), and
  [RXDK SDL2x](https://github.com/Team-Resurgent/RXDK-SDL2x).

### RXDK-360 port-enabler source review

- Read upstream repository metadata, README, license, headers, and implementation
  files from `Stu1dd3m0n9/xbox-360-port-enablers` at
  `c541aae8ec1f475d8b38c5c73bd4961d679b2ae8` (2026-09-22). GitHub reports
  MIT; the repository contains a matching MIT license.
- The `sdl360` module is not SDL2. It provides a narrow C API implemented with
  RXDK-360/XDK D3D9, XAudio2, XInput, Windows/XDK threads and timing. Separate
  modules provide TCP and Lua proof-of-concept support. The build script is
  Python/Windows-specific and contains developer-local paths, so it is not a
  Proteus CMake portlib recipe.
- Its README claims real-hardware tests. Its hardware notes warn that runtime
  shader compilation and `fopen()` can hang, returning from `main()` powers the
  console off, backbuffer locking is unsafe, and texture upload requires XDK
  XG tiling. These are upstream reports, not Proteus results.
- No source was cloned or executed. No XDK or RXDK-360 is installed locally;
  this review does not establish Proteus Xbox 360 compiler, link, package, or
  runtime support.
- References: [repository and MIT license](https://github.com/Stu1dd3m0n9/xbox-360-port-enablers),
  [sdl360 video source](https://github.com/Stu1dd3m0n9/xbox-360-port-enablers/blob/c541aae8ec1f475d8b38c5c73bd4961d679b2ae8/sdl360/sdl360_video.cpp),
  [hardware notes](https://github.com/Stu1dd3m0n9/xbox-360-port-enablers/blob/c541aae8ec1f475d8b38c5c73bd4961d679b2ae8/docs/HW-NOTES.md), and
  [RXDK-360](https://github.com/Team-Resurgent/RXDK360).

# PS3 SPU toolchain probe (2026-12-20)

- Using the existing local `$PS3DEV` installation, `tests/ps3_spu_toolchain_probe.cmake` compiled and linked a small SPU ELF with `spu-gcc`, embedded it with `powerpc64-ps3-elf-embedspu`, and linked the embedded object as a PPU relocatable object.
- Command: `cmake -DPS3DEV=/home/topher/bin/ps3dev -DTEST_ROOT=/tmp/proteus-ps3-spu-cmake -P tests/ps3_spu_toolchain_probe.cmake`.
- This does not prove a runnable PPU title, SPU launch, DMA behavior, synchronization, performance, emulator support, or hardware behavior. No SDK files were modified. See [`platforms/ps3.md`](platforms/ps3.md).

# Native no-console-SDK build gate (2026-12-20)

- Configured the root Manager with CLI and tests enabled, GUI disabled, and all console/mobile SDK environment variables unset. The native Manager and test binaries built successfully.
- Command: `env -u DEVKITPRO -u DEVKITPPC -u DEVKITARM -u DEVKITA64 -u PS3DEV -u PSL1GHT -u PSPDEV -u VITASDK -u NXDK -u NXDK_DIR -u XSDK_ROOT -u XSDK_TOOLCHAIN -u ANDROID_NDK -u ANDROID_NDK_ROOT cmake -S . -B /tmp/proteus-manager-host-check -G Ninja -DCMAKE_BUILD_TYPE=Release -DPROTEUS_BUILD_CLI=ON -DPROTEUS_BUILD_GUI=OFF -DPROTEUS_BUILD_TESTS=ON`.
- The no-SDK Manager CTest suite passed 20/20, including standalone Engine configure/build and its 39 tests. The first Engine suite run had one sandbox-only failure: `network_tcp_framing` could not create a loopback socket. The same test passed when rerun with reviewed elevated execution, and the full no-SDK suite then passed 20/20. All 39 Engine tests passed in that final run.
- The Engine build is independent of the Manager and was configured as a native Linux profile; no console toolchain or SDK was selected. This does not verify the GUI build, Android packaging, console runtime, emulator, or hardware behavior.

# Portlib dependency planning (2026-12-20)

- Added recipe dependency declarations with explicit `host` or `target` scope, a versioned portlib manifest schema, and a lockfile schema. The current catalog records the Wii U `libpng → zlib` target dependency.
- The planner performs dependency-first ordering, platform selection, unknown-dependency and cycle rejection, and emits cache identities containing source/revision/patch inputs, scope, target platform, ABI, toolchain, configuration, and dependency identities. These are structured cache identities, not cryptographic digests. Lockfile serialization and cache reuse are not implemented.
- A catalog entry with only upstream provenance and no platform recipe is rejected as a target build (`nlohmann-json` on Wii U is the regression fixture). Upstream existence alone is not treated as console build support; generic upstream sources remain usable as explicitly scoped host tools.
- Commands: `cmake --build /tmp/proteus-manager-host-check --target portlib_repos_test proteus --parallel 2`; `ctest --test-dir /tmp/proteus-manager-host-check --output-on-failure -R '^(portlib_repos|portlib_plan_cli)$'` (2/2 passed after the regression check). JSON syntax validation passed for the recipe manifest and both schemas.
- `PROTEUS_WORKSPACE=/tmp/proteus-port-plan-manual PROTEUS_PORTLIB_MANIFEST=$PWD/recipes/portlibs.json /tmp/proteus-manager-host-check/manager/cli/proteus port-plan wiiu --name libpng` emitted `zlib` then `libpng` and included the detected Wii U toolchain in the identities. Planning fetched no sources and executed no recipe commands. Portlib builds, staging, ownership, linked consumers, and real console compilation remain open.
- Recipe selection now distinguishes `source`, `sdk-package`, and `investigation`; `port-plan` accepts `--mode preferred|source|sdk-package`. Preferred selection chooses an SDK package where both it and a source recipe exist. The Vita SDL2 catalog has both a PSP/Vita SDK package entry and a separate Proteus-patched 2.32.10 source entry; tests assert preferred Vita selection chooses the SDK package and explicit source mode selects the patch recipe. This remains planning metadata: installed package detection, ABI validation, and adoption/link verification are still required before a package is usable.

# Vita SDK-native SDL2 adoption probe (2026-12-20)

- The current `/opt/vitasdk` contains `arm-vita-eabi/include/SDL2/SDL.h`, `lib/libSDL2.a`, and `lib/cmake/SDL2/SDL2Config.cmake`. Its target `sdl2.pc` reports SDL2 **2.26.3** (the package file contains a stale `/usr/local/vitasdk` prefix; Proteus rewrites it to the detected SDK root during target pkg-config discovery).
- `cmake --preset vita` configured with VitaSDK GCC 10.3.0, selected the SDK SDL2 config, and resolved image, mixer, net, and TTF libraries. A full preset build stopped at the pinned cgltf ExternalProject download because the Git clone could not access the network.
- Reconfigured the same build directory with `cmake --preset vita -DPROTEUS_ENGINE_ENABLE_GLTF=OFF -DPROTEUS_ENGINE_BUILD_SDL2_TESTS=ON`, then built `proteus_sdl2_portlib_test`. The SDL2 consumer compiled and linked successfully as a static 32-bit little-endian ARM EABI5 executable using the installed SDK package. It was inspected with `file` and the Vita `readelf`; it was not executed on the host or on Vita hardware.
- This confirms an SDK-native SDL2 consumer link for this legacy VitaSDK install, not adoption tooling, package-manager inventory, runtime geometry pixels, audio, or hardware behavior. The local SDK package is 2.26.3; a separate earlier probe built and linked the patched 2.32.10 source recipe (see the SDL2 2.32.10 Vita probe above). PSPDEV and its SDL2 package remain unavailable locally.

# Portlib lockfile output (2026-12-20)

- Added `proteus port-lock PLATFORM --name PACKAGE [--mode ...] [--lockfile PATH]`. Without a path, the versioned JSON lock is written to stdout. With a path, the command writes a sibling temporary file and publishes it with an atomic no-overwrite hard link; existing lockfiles are preserved and rejected.
- The lock records schema version, platform, ABI, toolchain identity, normalized build profile, dependency-first package order, host/target scope, selected recipe mode, cache identity, and source/revision/patch metadata. It does not contain credentials. SDK package presence is not probed and no source or recipe command is run.
- Added `portlib_lock_cli` to create and inspect a Wii U `libpng` lock, assert `zlib` precedes `libpng`, and verify a second write is rejected. Manager build passed; `portlib_repos`, `portlib_plan_cli`, and `portlib_lock_cli` passed (3/3). The lock schema was syntax-checked with Python's JSON parser.
- Lockfiles record the requested root package and selected mode. `port-lock-check` resolves the current DAG again and compares the complete ordered package/source metadata plus cache identities, along with platform, ABI, toolchain, and profile. It fails on catalog or build-input drift and never fetches sources.
- Extended `portlib_lock_cli` to verify an unchanged lock and reject a deliberately modified cache identity. The focused portlib suite passed 4/4 after this update.

# SDK-native package presence check (2026-12-20)

- Added read-only `proteus port-check PLATFORM --name PACKAGE [--sdk SDK_ROOT]`. It selects an `sdk-package` manifest entry and checks only the relative `probe_root` and `required_files` declared there; paths that escape the selected SDK root are rejected while loading the catalog. It never changes SDK contents and does not claim a compile/link result.
- Vita SDL2 declares `arm-vita-eabi` plus its SDL2 header, archive, and CMake config. `port-check vita --name sdl2` found all three under `/opt/vitasdk/arm-vita-eabi`; the separate static ARM EABI5 SDL2 consumer link remains the compile/link evidence.
- `portlib_sdk_package_probe` creates a synthetic Vita package layout, confirms a present package, removes the archive, and confirms the missing file is reported. A fresh Debug Manager build completed; `portlib_repos`, `portlib_plan_cli`, `portlib_lock_cli`, and `portlib_sdk_package_probe` passed (4/4). PSP package-file probing is not configured because PSPDEV is absent and its installed prefix layout has not been verified locally.

# Independent zlib package consumers (2026-12-20)

- Added `tests/portlib-probes/zlib-cmake-consumer`, a standalone CMake project using `find_package(ZLIB)` and `ZLIB::ZLIB`; its program compresses and restores a fixed payload.
- Native Linux selected system zlib 1.3, built the consumer, and passed `zlib_roundtrip` (1/1).
- Wii U configured through `cmake/toolchains/Proteus.cmake` with devkitPPC GCC 16.2.0, selected `/opt/devkitpro/portlibs/ppc/lib/libz.a` version 1.3.1, and compiled/linked a static big-endian PowerPC ELF32.
- PS3 configured with PS3DEV PPU GCC 7.2.0, selected `/home/topher/bin/ps3dev/portlibs/ppu/lib/libz.a` version 1.2.13, and compiled/linked a static big-endian PowerPC64 PPU ELF.
- Console executables were inspected with `file` and the SDK `readelf`; neither was executed. These are linked-consumer checks of existing SDK packages, not Proteus source rebuilds or staged installs.

# Independent libpng consumers (2026-12-20)

- Added `tests/portlib-probes/libpng-cmake-consumer`, which uses CMake `FindPNG`/`PNG::PNG` plus `ZLIB::ZLIB` and the classic libpng read API (also available in PS3's older libpng 1.4). The native Linux build found libpng 1.6.43 and decoded the sample mascot PNG; `libpng_decode` passed (1/1).
- Wii U used CMake `FindPNG` to locate `/opt/devkitpro/portlibs/ppc/lib/libpng.a` 1.6.55 and zlib 1.3.1, then linked a static big-endian PowerPC ELF32.
- PS3 used CMake `FindPNG` with explicit `PNG_PNG_INCLUDE_DIR` and `PNG_LIBRARY_RELEASE` pointing into the existing PS3DEV portlib prefix. It linked libpng14 1.4.4, zlib 1.2.13, and `m` into a static big-endian PowerPC64 PPU ELF. The first pkg-config imported-target attempt failed because the vendor `.pc` file embeds `/home/runner/work/ps3dev/...`; the first CMake FindPNG link also showed the SDK archive's unresolved `pow` calls until `m` was linked. No SDK files were modified.
- Wii U and PS3 ELFs were inspected but not run. These tests prove linked consumer compatibility for existing SDK packages, not Proteus source rebuilds, package staging, or target image output.

# Local CMake portlib staging vertical slice (2026-12-20)

- Added `proteus port-build-cmake PLATFORM --name ID --port-source DIR`. The caller supplies the source tree explicitly; the action does not fetch repositories or execute recipe scripts from the catalog. It configures with the Proteus dispatcher, builds out of tree under `workspace/cache/_build/portlibs/`, installs under `workspace/cache/staged-portlibs/<platform>/<id>/<config>/`, validates CMake's install manifest remains inside that stage, and records a provenance receipt with source path, target, configuration, toolchain fingerprint, and installed file list.
- Added `proteus port-promote PLATFORM --name ID`. The implementation validates the stage receipt and every listed path, rejects existing files and ownership records, holds a lock under the managed prefix, and rolls back files published during a failed promotion. The focused CMake fixture covers stage overwrite rejection, successful promotion, ownership record creation, and duplicate promotion rejection. The restricted compiler attempts timed out while parsing standard headers, but the manager build succeeded outside that boundary and `ctest --test-dir /tmp/proteus-manager-debug-check -R '^portlib_cmake_staging$' --output-on-failure` passed 1/1. This copies into Proteus workspace prefixes only; it does not alter SDK-owned portlibs.
- The stage is isolated from both vendor SDK directories and the managed platform sysroot. Existing stages are rejected. Promotion publishes files with no-overwrite hard links under a prefix lock and removes files it published if a later step fails. Automatic cleanup of empty directories and stale lock recovery are not implemented.
- Added `proteus port-uninstall PLATFORM --name ID`. It reads the package's ownership manifest, validates every path stays inside the managed prefix, refuses paths that another package manifest also owns, and removes only package-listed files. New promotions also write a SHA-256 receipt; uninstall validates all present files before removing any, and refuses modified files. Legacy `.port` records without a digest sidecar remain supported. On a file removal error it leaves the ownership manifest for retry; missing files are reported and do not prevent cleanup.
- Added an internal streaming SHA-256 implementation with known-answer checks for the empty string, `abc`, and a 100-byte multi-block input. After rebuilding the manager, `ctest --test-dir /tmp/proteus-manager-debug-check -R '^(content_hash|portlib_cmake_staging)$' --output-on-failure` passed 2/2. The lifecycle fixture covers changed-file refusal, shared-file protection, restoring the staged file, and successful uninstall. This remains a native Linux fixture only.
- Full configured host suite: `ctest --test-dir /tmp/proteus-manager-debug-check --output-on-failure --parallel 2` passed 25/25 in 567.55 seconds. This includes manager/CLI tests, SDK/toolchain fixtures, external CMake workflow, and native Engine configure/build/tests. Console SDK compilation and execution are outside this suite and are not implied.
- `portlib_cmake_staging` built a synthetic static CMake library through the CLI, checked the installed archive/header and receipt, then confirmed a second invocation cannot overwrite the stage. Focused tests `portlib_repos`, `portlib_plan_cli`, `portlib_lock_cli`, `portlib_sdk_package_probe`, and `portlib_cmake_staging` passed (5/5). This exercises only the native Linux profile; no console source build is claimed.

# Xbox 360 local SDK recheck (2026-12-20)

- Found a clean LibXenon source checkout at `/home/topher/.local/proteus/src/libxenon`, commit `6be28d945d6a26919ec451db62c2b23bda0cd6a4`; no Xenon compiler was found in the inspected local binary/SDK roots. The managed LibXenon prefix contains only its Proteus marker and dependency metadata. No XSDK checkout or compiler was found.
- Reviewed, but did not run, LibXenon's `toolchain/build-xenon-toolchain`. It downloads several dependencies without integrity checks, may invoke `sudo`, runs `rm -rf build` in its own source directory, and hardcodes `/opt/local` for GCC prerequisites. These are reasons to build from a reviewed, staged recipe rather than execute the upstream script as-is.
- Ran `PROTEUS_WORKSPACE=/tmp/proteus-xsdk-reviewed-plan proteus sdk-plan xbox360-xsdk --revision 9e6de98f6b5d737bce0fecd2864edae94bdd2637`. Planning created the usual empty workspace directory skeleton and printed clone, compiler build, SDK make, and copy steps; it created no SDK destination or source checkout. Inspected `tools/toolchain/build.sh` at the pinned XSDK commit: it verifies SHA-256 for all three downloaded GNU archives and uses explicit `PREFIX`, `WORK`, and bounded `JOBS`. Execution remains unapproved and untested.

# PSPDEV and VitaSDK install-plan validation (2026-12-20)

- `sdk-plan psp` previously failed because PSPDEV is a release-based aggregate with no single source commit. It now emits the host-specific official release workflow and exact `--url`/`--sha256` requirements; `sdk-catalog-install psp` refuses source mode with guidance and accepts only the reviewed archive path. No release was downloaded or installed.
- Pinned VitaSDK's `vdpm` bootstrap to signed release v0.1.6 commit `74112e6d2c8d120f4e8fe3dc9e1df88d214537f7`, with `VITASDK_CHANNEL=2026.08`. `sdk-plan vita` now prints the full commit, environment, clone, and bootstrap commands without creating source or SDK files. The `sdk_acquisition_plans` fixture passed; no Vita install or package update was run.

# PSP archive installation guard fixture (2026-12-20)

- Added `sdk_archive_install`, an offline host fixture that places a fake `curl` first on a private test `PATH`, creates a local tar archive, and invokes the real `Workspace::execute("sdk-install")` flow.
- A deliberately incorrect digest is rejected before the managed SDK destination is created. The correct digest extracts the fixture into the managed destination, and a subsequent install is refused because the destination already exists. `cmake --build /tmp/proteus-manager-debug-check --target sdk_archive_install_test --parallel 2` succeeded; `ctest --test-dir /tmp/proteus-manager-debug-check -R '^sdk_archive_install$' --output-on-failure` passed 1/1.
- This validates the local HTTPS/archive installer control flow with a substituted downloader; it does not contact GitHub, verify a PSPDEV release digest, validate PSPDEV contents, or compile PSP software.
- Added a synthetic PSPDEV GitHub release response fixture. `psp_release_resolver` selects the Ubuntu x86_64 archive and its `sha256:` digest from the newest stable release while ignoring the ARM64 asset; it verifies the URL/digest output format without contacting GitHub. The actual PSPDEV release and archive checksum remain subject to live metadata review.
- Added `psp_release_host_matching` for Linux x86_64 and macOS arm64 selection plus a clear native Windows-to-WSL rejection. These checks use synthetic asset metadata, not live provider responses.

# Standalone installed toolchain consumer (2026-12-20)

- Installed `proteus-toolchain/InstallToolchain.cmake` into `/tmp/proteus-direct-toolchain-probe/Proteus Toolchain`, a prefix containing spaces. A separate C++ CMake consumer at a spaced project path configured with the installed `<prefix>/Proteus.cmake`, `PROTEUS_PLATFORM=linux`, and a workspace under `/tmp`.
- `cmake --build` produced an x86-64 Linux executable and the executable ran with exit code 0. This verifies installed dispatcher relocation, path quoting, and native standalone CMake use without the Workbench or Engine. It does not validate a console compiler or SDK.

# Versioned platform registry and Vita alias (2026-12-20)

- Added `proteus-toolchain/platform-registry.json` (schema version 1) as the dispatcher source for platform IDs, CMake wrapper stems, and platform aliases. The source-checkout dispatcher reads the registry before `project()`; both the standalone installer and Workbench workspace installer stage it beside `Proteus.cmake`.
- Updated and ran `tests/toolchain_paths_test.cmake`. The fake Wii U project configured and built through a vendor toolchain with paths containing spaces; the test also verifies missing-SDK diagnostics, missing/unknown platform rejection, profile mismatch rejection, target-only library/package lookup, and idempotent toolchain evaluation.
- Reinstalled the standalone dispatcher into a prefix containing spaces and reconfigured/built the independent Linux consumer successfully. Then configured and linked the same independent C++ consumer using `PROTEUS_PLATFORM=psvita`, the local `/opt/vitasdk` vendor toolchain, and the installed registry. Output is a statically linked ARM EABI5 ELF. The Vita executable was inspected but not run.

# Full Manager and native Engine CTest recheck (2026-12-20)

- `ctest --test-dir /tmp/proteus-manager-debug-check --output-on-failure` passed all 29 Manager CTest entries. This includes SDK acquisition and discovery fixtures, Xbox NXDK/XSDK toolchain dispatch, toolchain idempotence, SDK portlib ordering, the SDL2 target-prefix fixture, and native Engine configure/build orchestration.
- The nested native Engine run passed all 39 Engine tests, including TCP frame round trips, scene and input tests, GX2 shader source checks, OpenGL reference rendering, and SDL2 geometry tests.
- The loopback networking test could not create a socket inside the restricted sandbox. Running the same `proteus_network_loopback_test` executable outside that sandbox passed; the full CTest suite then passed with local loopback access. This is host-test environment behavior, not console network validation.
- A separate isolated rerun of `find_sdl2_target_prefix` passed and resolved SDL2 from its synthetic selected SDK prefix. No console targets were built or executed by this Manager/Engine CTest run.

# Xbox 360 XSDK renderer and SDL scope review (2026-12-20)

- Reviewed the current public XSDK overview and parity documentation. Upstream describes a direct Xenos GPU API, an `xsdk_add_xex()` CMake helper, offline shader tooling, and console-test evidence. Those statements describe upstream XSDK only; no XSDK checkout, compiler, XEX, or Proteus Xbox 360 runtime was validated here.
- Reviewed the upstream SDL-xenon project and XSDK parity matrix. SDL-xenon is SDL 3.4.10 and reports audio, controller, path, thread, and timer support; video/rendering is left to XSDK's GPU layer or vulkan4xenon. This does not establish an SDL2 port or `SDL_RenderGeometry` support.
- The resulting Proteus direction is to map the portable geometry facade to an XSDK-backed Xenos renderer and treat SDL2 compatibility as a distinct layer. The adapter and target proof remain open in M15.

# GX scissor clipping on GameCube and Wii (2026-12-20)

- Added `proteus_gfx_gx_set_scissor()` and a checked pixel-space rectangle helper. Signed origins are clipped at the left/top edges, extents are clipped to the selected framebuffer, and a fully outside or empty rectangle becomes a zero-area GX scissor. Framebuffer coordinates beyond libogc's documented 2047 range are rejected. Existing GX 2D/3D draws now preserve the current caller scissor instead of replacing it with the full framebuffer.
- `gx_scissor_clipping` passed on the native host helper. Cases cover in-bounds, negative origins, right/bottom clipping, fully outside and empty rectangles, invalid framebuffer dimensions, and large unsigned extents.
- Configured with the `gamecube` and `wii` Engine presets using devkitPPC GCC/G++ 16.2.0; `proteus_gx_geometry_link_probe` and `proteus_gx_3d_link_probe` compiled and linked for both targets. All four outputs were inspected as statically linked, big-endian PowerPC ELF32 executables. None was run on console hardware.
- GX scissor state is caller-owned; state save/restore, pixel output, and physical console validation remain open.

# GX full-texture update on GameCube and Wii (2026-12-20)

- Added `proteus_gfx_gx_texture_update_rgba8()` for owned GX RGBA8 textures. It validates a full image with optional row pitch, waits with `GX_DrawDone()` before touching storage, retile-copies into the existing aligned allocation, flushes its CPU cache range, and invalidates the GX texture cache. The update API is synchronous and does not change dimensions or support subrectangles/mip chains.
- Extended `gx_rgba8_texture_tiling` to update the same destination allocation repeatedly and verify that invalid row pitch leaves its prior contents unchanged. The focused host CTest passed.
- Rebuilt the `gamecube` and `wii` Engine presets with devkitPPC GCC/G++ 16.2.0. `proteus_gx_geometry_link_probe` (C++) and `proteus_gx_3d_link_probe` (C) both compiled and linked for each target. The four outputs are static, big-endian PowerPC ELF32 files; none was run on hardware.
- Texture update output, GX cache behavior, and the `GX_DrawDone()` stall cost remain unverified on target.

# GX depth clear in the native color-clear path (2026-12-20)

- libogc documents that Z-buffer clearing during `GX_CopyDisp()` depends on the GX Z update-enable state. The GX 2D renderer disables Z updates, so relying on the prior state could leave stale depth values after a frame ending in 2D.
- The GX clear path now enables Z writes before setting `GX_SetCopyClear(..., GX_MAX_Z24)` and calling `GX_CopyDisp()`. It also enables color and alpha updates, then leaves depth writes enabled for the next 3D pass; the 3D adapter sets its `GX_LEQUAL` depth mode before drawing.
- Rebuilt the GameCube and Wii GX clear, 2D, and 3D consumers with devkitPPC GCC/G++ 16.2.0; all compile/link probes pass. No console or emulator depth output was run.

# Vita preset and legacy vdpm follow-up (2026-12-20)

- Reconfigured the `vita` Engine preset with the installed `/opt/vitasdk` toolchain and built `proteus_sdl2_portlib_test`; CMake reported no work remaining. This remains a static cross-build against the March 2023 VitaSDK tree, not runtime or package-update evidence.
- Inspected `/opt/vitasdk/bin/vdpm` after discovering its CLI does not accept `--version`: the script takes a package name and invokes `curl`/`tar`. The accidental `vdpm --version` invocation failed DNS resolution before extraction; no `/tmp/vdpm_install_--version` marker or SDK files were created. Future identification uses SDK/compiler metadata, and a current VitaSDK install remains a separate, unperformed action.
- Updated the Xbox 360 SDK review with XSDK's upstream-reported console milestones through 58 (2026-10-21). This is upstream evidence only; Proteus still has no XSDK compile, XEX, or runtime validation.

# Manifest-driven portlib patch preparation (2026-12-20)

- Added `proteus port-prepare PLATFORM --name PACKAGE --port-source DIR [--port-revision REV]`. It resolves the source recipe and ordered patch list from the manifest, copies the caller-supplied source tree to a unique workspace cache path, and applies each patch using `patch` launched through the argument-vector process runner. Existing output is refused; failed partial trees are preserved for inspection. Internal relative symlinks are preserved only when their resolved targets remain inside the source root.
- Source recipe locations may declare `cmake_options` as an array of `-DNAME=value` argv entries. The manifest parser rejects malformed entries and CMake/Proteus dispatcher overrides, and the resolved recipe cache key includes each option. `port-build-cmake` accepts `--port-revision` to bind a caller-supplied CMake source tree to one source recipe, pass its declared options, and record its revision/cache key/options in the staging receipt. It still does not fetch sources or apply patches; run `port-prepare` explicitly first when the recipe has a patch series. SDL2 2.32.10 OGC recipes declare static video/render configuration and disable unused haptic/HID/sensor/test components. The PS3 recipe sets `PSL1GHT=ON`, `SDL_LIBC=ON`, the same static/unused subsystem profile, and exposes `ppu/include` plus `portlibs/ppu/include` through the Proteus PS3 wrapper without replacing vendor flags. Without `SDL_LIBC=ON`, the generated config omitted integer/size types and compilation failed. A configure with the full recipe options passed; the first all-target compile was stopped at 42% to disable SDL's test library, so staged compile/link/install remains unverified.
- Re-ran the PS3 SDL2 2.32.10 recipe through `port-build-cmake` after adding `PSL1GHT=ON`, `SDL_LIBC=ON`, and disabling `SDL_TEST`, `SDL_TESTS`, haptic, HIDAPI and sensor components. Proteus selected PPU GCC 7.2.0, built `SDL2-static`, installed its headers, CMake config, license and archives into `/tmp/proteus-ps3-manager-stage2/cache/staged-portlibs/ps3/sdl2/release`, and wrote the package receipt. A separate CMake consumer using `SDL_RenderGeometry` linked as a PPU ELF when configured with `SDL2_DIR` pointed at that staged config. Without `SDL2_DIR`, CMake's SDK-first package discovery selected the existing SDK SDL config, whose exported include path is a stale upstream build path; the staged package was therefore explicitly selected for this verification. No vendor SDK or sysroot was modified. This is compile/link/install evidence only; no PS3 executable was run and no pixels/audio/input were tested. The source tree was locally supplied; `port-build-cmake` did not fetch or patch it in this run.
- Patch file SHA-256 values now participate in the portlib plan/cache key, so changing a patch under the same path changes the resolved build identity. `--port-revision` disambiguates same-platform recipes such as PS3 SDL 2.0.18 and 2.32.10.
- The native Debug Manager build completed and focused `portlib_repos` plus `portlib_manifest_patch_prepare` tests passed (2/2). The fixture verifies patch application, source preservation, an in-tree symlink, and overwrite rejection.
- Applied the actual PS3 SDL2 2.32.10 manifest patch sequence to a workspace copy. To provide an offline source-tree check, the input was copied from the already patched SDL tree and the two tracked patches were reversed on that disposable copy before `port-prepare` applied them forward. Both patches then applied in order, and `diff -qr --no-dereference` found the prepared result identical to the existing patched tree that had already compiled and linked in the earlier PS3 probe. This exercises preparation mechanics against the exact tracked patch content, but is not a fresh upstream download or a clean SDL rebuild; those are still required for full recipe validation. No upstream source, SDK, or binary was modified by `port-prepare`.

# NodeUI Theme and Editor scene viewport (2026-12-20)

- Added a shared inherited `Theme` palette and `Panel` node. Native SDL2 draws panel fills and borders and uses inherited button, focus, and text colors. `proteus_scene_display_ui_test` exercises a pixel in the panel fill and its border; `scene_display_ui_routing` passed 1/1. `scene_json_runtime_load` also passed after adding a nested Panel JSON node (2/2 combined focused tests).
- The host Editor now renders a scaled 640×360 Control canvas with a grid, previews Panel/Button/Label/TextureRect/Sprite2D nodes, selects clicked nodes in the existing Inspector and updates a selected node's serialized position when dragged. Texture nodes are placeholders; the preview does not yet use the Engine SDL2 UI renderer and has no resize handles or 3D view. The final `manager/gui/main.cpp` translation unit passed a direct C++17 syntax check against the pinned host headers.
- Extracted SDK catalog loading, SDK path expansion, resource-root resolution, and `Workspace::discover` from `manager/core/host.cpp` into the `Proteus::sdk-discovery` static library. `proteus-core` links it as a public dependency, allowing the SDK profile service to be built and linked separately. The Debug `proteus-core` build and CLI relink completed after this target split. Focused `sdk_discovery`, `xbox_lld_environment`, `ps3_cxx_compiler_override`, and `xbox_nxdk_compiler_override` tests passed 4/4. The Workbench's broader action dispatcher still resides in `host.cpp` and is a follow-up decomposition task.
- A subsequent portlib test link exposed `Workspace::sdk_dir` crossing the static-library boundary from SDK discovery back into `proteus-core`. Moved that method into `Proteus::sdk-discovery`, rebuilt the Debug core and `portlib_repos_test`, and reran the test successfully with the added PS3 SDL2_image/SDL2_ttf recipe assertions.

# PS3 SDL2_ttf and media consumer link (2026-12-20)

- At this checkpoint, the PS3DEV portlibs provided SDL2 2.0.22, SDL2_mixer 2.0.4, FreeType 2.4.3, zlib 1.2.13, MikMod, Vorbis, and Ogg, but no SDL2_ttf archive or Proteus PS3 recipe was present. The Engine therefore had no PS3 TTF target. The later bullets in this section record the Proteus workspace build that resolved this gap; the vendor SDK remains unchanged.
- Built the cached, pinned SDL2_ttf 2.24.0 source revision `2a891473eaf05ba1707a4b7913e6c4db7de7458a` with PS3DEV PPU GCC 7.2.0. CMake used system FreeType, disabled HarfBuzz, and disabled samples. The SDL2_ttf static archive and package metadata were installed to the Proteus-owned PS3 workspace overlay; no vendor SDK files were changed.
- Reconfigured and built the Engine with its SDL2_ttf adapter and installed the complete Engine package. The independent `engine/tests/consumer` TTF consumer compiled and linked as a PS3 PPU ELF. Its link dependencies include Proteus SDL2_ttf, FreeType, and zlib. The independent SDL2_mixer consumer also compiled and linked with the PS3 SDK's MikMod/Vorbis/Ogg archives, fixing the earlier raw SDL2_mixer unresolved-symbol failure.
- A fresh testbed configure against that Engine package produced a link command containing SDL2_image, SDL2_ttf, FreeType, zlib, and all SDL2_mixer codec archives. A separate build completed the full testbed executable using `CMAKE_BUILD_TYPE=Release` with `CMAKE_CXX_FLAGS_RELEASE='-O0 -DNDEBUG'` to keep PPU compile time manageable. `file` identifies the 28 MiB output as a statically linked 64-bit big-endian PowerPC ELF V1. No PS3 executable was run; PNG/JPEG decode, font rasterization, WAV playback, and display/audio output remain unverified on hardware.
- Added the pinned PS3 SDL2_ttf source recipe and static CMake options to `recipes/portlibs.json`. Recipe-only configure without manually supplied FreeType paths found the SDK FreeType package successfully. The Portlibs Manager fetch/prepare/build/install flow still needs an end-to-end staging test for this recipe.
- Built SDL2_image 2.8.4 at pinned revision `4641fd73853a60a448a2f352a865633bec6140e8` for PPU GCC 7.2.0 with the stb PNG/JPEG backend, installed it to the same Proteus overlay, rebuilt the Engine's SDL2_image adapter, and installed the Engine package. `engine/tests/consumer` with `PROTEUS_CONSUMER_IMAGE=ON` compiled and linked as a PPU ELF. Decode results and PS3 display output remain untested. Added this port profile with the same source revision and CMake feature options to `recipes/portlibs.json`.
- Inspected the PS3DEV `codec/vdec.h` and `libvdec.a`, then compiled/linked a temporary C probe calling `vdecQueryAttr` as a PPU ELF. This verifies only the SDK API link; decoder initialization, firmware behavior, callback delivery, frame conversion, audio sync, and RSX output were not exercised.

# NodeUI LineEdit and cross-target Simple Sample (2026-12-21)

- Added a `LineEdit` Control node with bounded UTF-8 input, backspace, pointer focus, submit/text-change callbacks, and SDL text-event routing. Callback functions and the emitted text are copied before invocation, so a callback may remove its own node without invalidating the active call. The scene input and JSON tests include the removal case.
- Rebuilt the Linux SDL Engine and ran its 38-test CTest suite. Thirty-seven tests passed in the sandbox; `network_tcp_framing` could not bind a loopback socket under sandbox restrictions. Running that same test with local socket access passed 1/1. This is host test evidence, not console network runtime evidence.
- Built the Proteus GUI target successfully after the SDK discovery library split. The GUI was compiled but not launched in this headless check.
- Built and linked the Engine plus the Simple Sample for GameCube, Wii, and Wii U with glTF import, image, mixer, TTF, and NodeUI enabled. The sample outputs are ELF32 big-endian PowerPC. None was run on an emulator or console.
- Built and installed a PS3 Engine profile using PS3DEV PPU GCC 7.2.0, Proteus SDL2 2.32.10, a workspace SDL2_ttf overlay, cgltf, and the RSX backend. The first build exposed that this toolchain's C++ library does not provide `std::to_string`; RSX UI text-key formatting now uses `std::ostringstream`, and the RSX UI static library builds. A fresh Simple Sample configure explicitly selected this Engine package after a stale `ProteusEngine_DIR` cache entry initially selected an older package. The sample compiled and linked as a static PPU ELF with glTF import, image, mixer, TTF, and UI enabled; scene JSON, video, and networking were disabled in this profile. No PS3 ELF was executed.
- Android NDK r30 configures and builds the Engine and Simple Sample for AArch64 as `libmain.so`, with glTF, image, mixer, TTF, and UI enabled. APK packaging remains unavailable because the installed Android SDK lacks the configured platform and Gradle is absent; no Android device execution is claimed.
- NXDK Engine/sample compilation reaches the final link stage, where `nxdk-link` fails because it cannot find `lld`. No Xbox sample executable is produced. Current shell discovery also does not find PSPDEV and the configured VitaSDK path does not exist, so those profiles remain unavailable in this environment.
- The sample has an original 4×4 transparent sprite atlas, WAV loop/effect cues, and a DejaVu Sans Mono font with its license notice. Linux dummy video/audio smoke runs covered menu and platformer modes; they establish host sample loading, not visual/audio quality on target.
- NodeUI remains a vertical slice. Typed/serializable signals, focus traversal, ItemList/tabs/containers/FileDialog, full Inspector authoring, and an Engine-backed Editor viewport are open; the current Editor is not yet self-hosted in Proteus Engine.
- The Linux menu and platformer smoke commands were rerun after the cross-target refresh and exited successfully with dummy SDL video/audio drivers. Output confirms scene loading, WAV playback startup, atlas/PNG/model loading, and TTF rendering setup; it does not measure actual sound output or rendered pixels.
- `ctest --test-dir build/proteus-cli-debug --output-on-failure` passed all 30 Workbench tests, including its nested native Engine build and test run. This includes SDK discovery, portlib planning/staging, toolchain path handling, and the TCP loopback test with local socket access.

# Default scene JSON dependency and sample integration (2026-12-21)

- Engine scene JSON is now enabled by default. CMake first checks the selected
  SDK/package prefix; if JsonCpp is absent and `PROTEUS_ENGINE_FETCH_JSONCPP`
  remains enabled, FetchContent resolves the pinned JsonCpp 1.9.6 commit
  `89e2973c754a9c02a49974d839779b151e95afd6` under the Engine build `_deps`.
  `PROTEUS_JSONCPP_SOURCE_DIR` remains available for offline source builds.
  FetchContent source-override configuration was verified with the cached
  checkout; this run did not download a fresh upstream repository.
- The Simple Sample no longer builds a separate JsonCpp copy. It uses the
  installed `Proteus::proteus-scene-json` target and calls
  `load_scene_json_file` through SDL_RWops-backed scene loading. CMake stages
  `scenes/main.scene.json` under the sample `assets/scenes` directory.
- Rebuilt the Linux Engine and passed all 38 CTests with socket access,
  including `scene_json_runtime_load`. Rebuilt the Linux sample; menu and
  platformer smoke runs loaded the staged scene JSON, PNG/font, atlas and WAV
  using dummy SDL drivers.
- Reconfigured, rebuilt, and installed Android and PS3 Engine profiles with
  JsonCpp 1.9.6 source in the Engine. Android's Simple Sample linked as an
  AArch64 shared `libmain.so`; PS3's linked as a static PPU ELF. Both CMake
  sample targets define `PROTEUS_TESTBED_HAS_SCENE_JSON=1`. Neither artifact
  was run. APK packaging and device/emulator JSON parsing remain open.
- Reconfigured the GameCube, Wii, and Wii U Engine profiles; each found the
  selected devkitPro JsonCpp package. Rebuilt and linked the three samples
  with `PROTEUS_TESTBED_HAS_SCENE_JSON=1` as big-endian PowerPC ELF32. They
  were not run on an emulator or console.
- Rebuilt the CLI and GUI targets, then reran the full Workbench suite with
  local socket access: 30/30 tests passed, including the nested native Engine
  build and test.
- Freshly built the existing Engine `proteus-sdl2-ttf` target for GameCube and Wii; Wii U's target was already up-to-date. All three SDKs have SDL2_ttf archives. These are library compile/link checks only; no installed independent font consumer or console glyph output was exercised.

# PSP and Vita toolchain refresh check (2026-12-20)

- PSP discovery found `PSPDEV=/home/topher/bin/pspdev` and the SDK-provided `/home/topher/bin/pspdev/psp/share/pspdev.cmake`; Proteus selected `/home/topher/bin/pspdev/bin/psp-gcc`. CMake failed the initial compiler test with `CPU ISA level is lower than required`. `readelf -n` reports the host compiler binary requires x86-64-v3; this host is an AMD E-300 with SSE4a but without the x86-64-v2/v3 feature set. The PSP toolchain path is detected, but compilation cannot run on this host. The SDK itself was not modified.
- The inherited environment has `VITASDK=/opt/vitasdk`, but `/opt/vitasdk` is absent and contains neither `share/vita.toolchain.cmake` nor `bin/arm-vita-eabi-gcc`. A fresh Proteus Vita configure therefore stops in toolchain discovery. Previous Vita results in this document are historical; they do not verify the current environment path.

# PS3 SDL 2.32 static consumer dependency (2026-12-20)

- A fresh full default Engine build against the Proteus SDL 2.32.10 PS3 fork failed while linking `proteus_sdl2_portlib_test`: the SDL archive's `SDL_malloc.c` referenced `pthread_mutex_*`, but the SDK generated SDL2 target did not propagate `libpthread.a`.
- PS3DEV contains `ppu/lib/libpthread.a`. Proteus's `FindSDL2.cmake` now appends `pthread` to imported PS3 SDL2 targets, leaving the SDK installation and portlib source untouched.
- Reconfiguring and rebuilding `proteus_sdl2_portlib_test` linked successfully against the same PS3 SDL 2.32.10 prefix. The follow-up full Engine build then completed, including SDL UI/image/mixer targets, the PS3 networking probe, and all configured Engine targets. This build uses SDL 2.32.10 but does not include SDL2_ttf because that separate configured overlay was not selected; the earlier TTF evidence remains from the other PS3 workspace profile.
- Upstream VitaSDK setup documentation uses `$VITASDK/share/vita.toolchain.cmake` as the CMake entry point ([VitaSDK getting started](https://vitasdk.org/), [official vita-toolchain file](https://github.com/vitasdk/vita-toolchain/blob/master/cmake_toolchain/vita.toolchain.cmake)). The next check needs the actual current SDK root. No SDK repository was altered.

# NodeUI keyboard focus traversal (2026-12-21)

- Added display-scoped `SceneTree::focus_next_text_control`, which traverses
  visible, enabled, editable LineEdits in tree order, wraps forward/backward,
  and clears focus from controls skipped by the traversal. SDL maps `Tab` and
  `Shift+Tab` into this API and enables/disables SDL text input accordingly.
- `scene_input_dispatch` covers first selection, hidden/disabled skipping,
  wraparound in both directions, and primary/GamePad display scoping.
  `scene_display_ui_routing` sends synthetic
  SDL keyboard events through `Sdl2UiRenderer::handle_event` for Tab and
  Shift+Tab. Both focused tests passed 2/2; the complete Engine suite passed
  38/38 after the SceneTree implementation was built.
- Engine and sample rebuilt on Linux; the installed Linux Engine 0.0.12 was
  consumed by the sample, whose dummy-driver menu smoke loaded scene JSON,
  image, font, and WAV. Android NDK r30 rebuilt and installed Engine 0.0.12,
  then linked the sample as AArch64 `libmain.so`.
- Scene and SDL UI libraries rebuilt for GameCube and Wii; Wii U also rebuilt
  its GX2 UI library. PS3 rebuilt SceneTree, SDL UI, and RSX UI targets with
  PPU GCC 7.2.0. No target binary was run. The C++ focus API is available to
  platform input adapters, but real keyboard/remote focus behavior is not
  demonstrated on console hardware.
- This does not complete NodeUI. General focus navigation across all Control
  types, editable cursor/selection, serializable signals/NodePath, layout
  containers, ItemList/tabs/FileDialog, complete Inspector authoring, and a
  self-hosted Engine-backed Editor remain open.

# NodeUI mixed Button and LineEdit focus (2026-12-21)

- Added `SceneTree::focus_next_control` and wired controller directions and SDL
  Tab/Shift+Tab to move through Buttons and LineEdits in scene order. Pointer
  activation now selects a Button as the shared focus target; accept activates
  Buttons or submits LineEdits. Disabled/hidden ancestors and the Wii U
  GamePad display boundary are respected.
- Fresh configure: `cmake -S engine -B build/engine/linux-v013 -G Ninja
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=$PWD/cmake/toolchains/Proteus.cmake
  -DPROTEUS_PLATFORM=linux -DPROTEUS_WORKSPACE=$PWD/build/proteus-workspace
  -DPROTEUS_ENGINE_BUILD_TESTS=ON -DPROTEUS_ENGINE_BUILD_EXAMPLES=ON
  -DPROTEUS_ENGINE_ENABLE_BOX2D=OFF -DPROTEUS_ENGINE_ENABLE_BULLET=OFF
  -DPROTEUS_ENGINE_ENABLE_OPENGL=OFF -DPROTEUS_ENGINE_ENABLE_GLTF=OFF`.
  Build passed. Full CTest reported 37/38 in the restricted sandbox because
  `network_tcp_framing` could not bind loopback; the isolated test passed when
  rerun with permission for a local socket. Therefore the suite passed 38/38
  across the two runs.
- The initial build with cgltf enabled could not fetch its pinned source because
  network access is restricted. This validation therefore does not include a
  fresh glTF-enabled build. The checked-in Linux Engine preset also failed
  configuration due to an old `PROTEUS_BOX2D_SOURCE_DIR` cache value.
- Android, GameCube, Wii, Wii U, and PS3 compile/link checks were run earlier
  against this SceneTree implementation. No console or Android runtime was
  executed for this version. Self-hosted Editor, remaining Control types,
  serializable signals, cursor editing, and FileDialog remain incomplete.

# Deterministic Engine baseline preset (2026-12-21)

- Added explicit `PROTEUS_ENGINE_ENABLE_BOX2D=OFF` and
  `PROTEUS_ENGINE_ENABLE_BULLET=OFF` values to the shared Engine preset base.
  The preset configure command `cmake --preset linux -S engine` now succeeds
  in the existing build directory, which previously rejected a stale Box2D
  source override even though this is intended to be the baseline profile.
- This was a configure-only check. Optional physics builds remain separately
  selectable and were not rebuilt by this change.

# LineEdit caret and selection editing (2026-12-21)

- Added UTF-8 code-point cursor position and selection-anchor fields to
  `LineEdit`, with SceneTree APIs for relative/boundary movement, select-all,
  selection replacement, Backspace, and forward Delete. SDL routes arrows,
  Home/End, Shift selection, Ctrl/GUI+A, and Delete. The SDL renderer places a
  caret by measuring the prefix and paints a selection highlight.
- `scene_input_dispatch` verifies multibyte movement and deletion, selection
  replacement, and select-all. `scene_display_ui_routing` verifies SDL text
  events, caret movement, shift selection, replacement, and Delete. Both pass.
- Full Linux Engine build completed. CTest passed 37/38 in the restricted
  sandbox because the network loopback test could not create a socket; that
  isolated test passed when rerun with local socket permission (38/38 total).
- Android arm64, GameCube, Wii, Wii U SceneTree/SDL/GX2 UI, and PS3
  SceneTree/SDL/RSX UI targets compiled/linked. No target execution.
- Original Xbox/NXDK configure was attempted and failed the C compiler link
  probe: `nxdk-link` reports `lld: not found`. The host does not currently
  provide `lld` or `ld.lld` on PATH. PSP/Vita and the other SDK statuses are
  unchanged; this milestone does not resolve those toolchain blockers.

# Typed UI signals and NodePath lookup (2026-12-21)

- `Signal<...>` now supports multiple typed listeners, connection IDs,
  disconnect, lambda assignment, and a copied listener snapshot during emit.
  Button and LineEdit use this primitive. Existing callback removal tests still
  pass because SceneTree snapshots the signal before invocation.
- `Node::get_node` and `SceneTree::get_node` resolve child paths, parent
  traversal, and absolute paths rooted at the scene tree. Tests check a nested
  target and a missing target.
- Focused Linux `scene_input_dispatch` and `scene_display_ui_routing` tests
  pass. Full Engine CTest passed 37/38 in the restricted sandbox; the isolated
  loopback test passed with socket permission. Android arm64, GameCube, Wii,
  Wii U/GX2, and PS3/RSX SceneTree/UI targets compiled/linked. No target was
  executed.
- Scene JSON does not serialize signal connections and the Editor has no
  connection inspector or script-method registry. Those remain required for
  Godot-style scene signals; this is only the runtime C++ foundation.

# Serialized NodeUI signal connections and sample integration (2026-12-21)

- Scene JSON now validates and stores source node/signal, target NodePath, and
  named method connections for Button `pressed` and LineEdit `text_changed` /
  `text_submitted`. SceneTree binds C++ callbacks explicitly and dispatches
  loaded connections. Tests cover valid activation/submission and rejection of
  unsupported signal/source combinations.
- Host project scene documents validate connections, preserve them through
  JSON save/load, and prune links whose endpoints disappear during platform
  filtering. `ctest --test-dir build/proteus-cli-v013 -R '^project_manifest$'`
  passed.
- `cmake --build build/engine/linux-v013 --parallel 2` completed. Full Linux
  CTest passed 37/38 in the sandbox; `network_tcp_framing` passed separately
  with local socket permission, completing 38/38. Android arm64, Wii U/GX2,
  and PS3/RSX scene JSON targets compiled/linked; GameCube/Wii UI targets had
  compiled/linked earlier in this sequence. Target binaries were not run.
- Installed the rebuilt Engine into the local Linux workspace, rebuilt
  `templates/proteus-game-testbed`, and ran
  `SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy build/testbed-linux-v010/proteus_game_testbed --menu --frames 4`.
  It loaded the scene document, rendered the menu under the dummy driver, and
  started the sample WAV. This is a host smoke check, not Android/console
  runtime evidence.
- The first sample build attempt used a stale Engine install and failed because
  the installed headers lacked the newly added connection API. Reinstalling
  current Engine and explicitly setting `ProteusEngine_DIR` resolved the
  mismatch. The Editor still lacks signal connection authoring and script
  method registration.


# Editor signal connection authoring (2026-12-21)

- Added a Node Inspector Signals section for Button `pressed` and LineEdit
  `text_changed`/`text_submitted`. It chooses a target node from scene paths,
  suggests a C++ callback method, validates edited method identifiers, and
  removes stored connections.
- Scene model operations rewrite connection NodePaths across subtree moves;
  the Inspector applies the same prefix rewrite on rename, and deleting a
  subtree removes connections that refer to it. The project manifest test
  covers indent/outdent path stability and explicit rename-prefix rewriting.
- `cmake --build build/proteus-gui --target proteus-gui --parallel 2` built and
  linked. The direct C++17 syntax check passed. The full Workbench build
  completed, then CTest passed 29/30. Its nested Engine suite passed 39/40;
  `network_tcp_framing` could not bind a socket in the sandbox. The elevated
  isolated rerun was attempted twice, but automatic permission review timed
  out before approving either command.
- `project_manifest` passed. No GUI interaction automation is registered, so
  visual authoring and connection invocation from a compiled GUI-authored
  sample remain manual verification work. No platform target or hardware was
  rerun for this Workbench-only change.

# CheckBox NodeUI (2026-12-21)

- `ninja -C build/proteus-gui proteus-gui` built and linked the Workbench after adding Inspector label, checked-state, and signal authoring.
- `ninja -C build/engine/linux-v013 proteus_scene_input_test proteus_scene_json_test proteus-ui-sdl2 proteus-engine` built. CTest `scene_input_dispatch`, `scene_display_ui_routing`, and `scene_json_runtime_load` passed 3/3. Coverage includes pointer/controller toggling, no duplicate signal on same-state assignment, JSON checked-state loading, and `toggled(bool)` method dispatch.
- The full Linux Engine suite passed 37/38 after reconfiguring the build directory for Engine 0.0.19. `engine_core` now passes with the bumped version; only `network_tcp_framing` fails because the sandbox cannot create a loopback socket. The prior elevated retry was declined by the permission review and was not repeated.
- Installed the rebuilt Linux Engine to the workspace overlay, configured and built `build/testbed-linux-v019`, and ran `SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy build/testbed-linux-v019/proteus_game_testbed --menu --frames 4`. It loaded the scene JSON, showed the sample menu startup path, and started WAV audio. The smoke run did not click/toggle the CheckBox.
- Android arm64 NDK r30 built `proteus-scene-json`, `proteus-ui-sdl2`, and `proteus-engine`. An initial sample configure correctly rejected the static-SDL workspace for APK use. Reusing the existing workspace with shared `libSDL2.so`, rebuilding the Engine there, and configuring a fresh directory produced a linked `libmain.so` sample. Wii U built `proteus-scene-json`, `proteus-ui-gx2`, `proteus-engine`, and `proteus_game_testbed.elf`. PS3 built `proteus-scene-json`, `proteus-ui-rsx`, `proteus-engine`, and `proteus_game_testbed` with PPU GCC 7.2.0.
- Non-Linux evidence is compile/link only. Android APK packaging, emulator/device execution, and console visual output were not tested. CMake reported no SDL2_ttf package in the PS3 profile; glyph rendering was not exercised.
- After replacing the CheckBox's internal signal listener with virtual activation (so callback assignment cannot erase toggle behavior), rebuilt and re-linked the Simple Sample for Linux, Android arm64, GameCube, Wii, Wii U, and PS3. Linux reran the dummy-driver menu smoke; it started WAV playback but did not dispatch a synthetic CheckBox click. The focused SceneTree tests passed again with both `pressed` and `toggled` callbacks asserted.
- Fresh PSP configure with the detected PSPDEV toolchain failed its compiler probe: `/home/topher/bin/pspdev/bin/psp-gcc: CPU ISA level is lower than required`. Vita configure failed because `/opt/vitasdk` is absent (the environment points there). Fresh original Xbox configure failed because `/home/topher/bin/nxdk/bin/nxdk-link` invokes missing host `lld`. No tool was installed and no SDK repository was changed.
- Full Workbench CTest finished 29/30; `engine-native-test` was 39/40 because its nested `network_tcp_framing` test cannot create a loopback socket in the sandbox. The 37/38 standalone Linux Engine run had the same sole socket failure. Android APK packaging was not attempted because `gradle` is not on PATH.

# PS3 TTF overlay and Android APK availability follow-up (2026-12-21)

- The standard PS3 workspace overlay does not have SDL2_ttf, but `build/proteus-workspace-ps3-sdl2-ttf/platforms/ps3` contains the earlier Proteus-built SDL2_ttf 2.24.0 package and Engine adapter. Configured current Engine source in `build/engine/ps3-ttf-v019` against that workspace and the cached JsonCpp 1.9.6 source (`build/_deps/host-deps-build/jsoncpp-prefix/src/jsoncpp`), with `PROTEUS_ENGINE_BUILD_RSX_RENDERER=ON` and `PROTEUS_ENGINE_BUILD_NATIVE_CLEAR=ON`.
- The complete Engine build passed in that profile. It installed to the TTF workspace; the current Simple Sample configured and linked in `build/testbed-ps3-v019-ttf`. `readelf -Ws` on the PPU ELF showed `TTF_OpenFont`, `TTF_RenderUTF8_*`, and `FT_Init_FreeType` symbols. This establishes linked font support only; no PS3 glyph output was run.
- Android SDK build tools (aapt/aapt2, d8, apksigner) and API 33 are present under `/home/topher/bin/android-sdk`; API 35 and Gradle are absent. SDL2 2.32.0 Java activity sources are available in the existing `build/_deps/host-deps-build/sdl2/android-project`, but the template still cannot run its Gradle packaging task with the current local toolset. The shared-SDL `libmain.so` build remains verified.
- The Editor scene preview now draws the CheckBox outline, checked mark, and label from the serialized `checked` and `text` properties. `ninja -C build/proteus-gui proteus-gui` built/linked and `ctest --test-dir build/proteus-gui -R '^project_manifest$' --output-on-failure` passed 1/1.

# Full platform rebuild and exact-package Simple Sample checks (2026-12-21)

- Bumped the Manager and Engine project versions to 0.0.20 before this run.
- Reconfigured and built the Engine from this worktree for Linux, Android arm64, GameCube, Wii, Wii U, PS3, Switch, and 3DS. SDK and vendor portlib roots remained unchanged. Offline configurations used the cached pinned JsonCpp 1.9.6 and cgltf 1.15 sources explicitly.
- Staged Engine installs under `/tmp/proteus-engine-install-v020/<platform>` and set `ProteusEngine_DIR` explicitly for each sample configure. This avoids the toolchain's normal preference for the persistent workspace package and ties each consumer result to the Engine artifacts produced in this run.
- The Simple Sample compiled and linked for Linux, Android arm64 (`libmain.so`), GameCube, Wii, Wii U, PS3, and Switch. Linux `--menu --frames 4` with SDL dummy drivers loaded scene JSON and the icon PNG and started the WAV audio path. No non-Linux target binary was executed.
- 3DS Engine compile/link passed, but the Simple Sample configure failed because the 3DS Engine package did not export `Proteus::proteus-sdl2`; the template requires SDL2. This is an Engine/sample integration gap, not a successful 3DS game build.
- PSP configure with explicit `PSPDEV=/home/topher/bin/pspdev` failed during the C compiler probe: `/home/topher/bin/pspdev/bin/psp-gcc: CPU ISA level is lower than required`. No PSP Engine or sample build followed.
- Vita configure still cannot resolve `/opt/vitasdk`; no `vita.toolchain.cmake` or `arm-vita-eabi-gcc` was found under `/opt` or `/home/topher/bin`. No Vita Engine or sample build is claimed.
- NXDK configure selected `/home/topher/bin/nxdk/bin/nxdk-cc`, but the C compiler link probe failed at `/home/topher/bin/nxdk/bin/nxdk-link: 7: lld: not found`. The local `nxdk-lib` tool exists; no Xbox Engine or sample build followed. SDK files were not modified.
- Native Engine CTest passed 41/41 with `network_tcp_framing` excluded. Workbench CTest passed 29/29 with `engine-native-test` excluded; `engine-native-configure` and `engine-native-build` passed. The loopback test remains unverified in this sandbox because local socket creation is restricted.
- Android SDK platform 35 and Gradle remain absent. The cached SDL Android project contains `SDLActivity.java`, but APK packaging, emulator execution, and device execution remain unverified. No Android tools were installed.
- NodeUI coverage includes SceneTree controls, pointer/controller activation, focus traversal, LineEdit editing, typed signals, JSON signal connections, CheckBox state/rendering paths, and Editor Inspector authoring. `ItemList`, tab/container layout, FileDialog, script method registration, and the Engine-backed Editor viewport remain unfinished; NodeUI is not complete.

# v0.0.21 tabs, Project Library, and refreshed SDK environment (2026-12-21)

- Added a runtime `TabContainer` with current-page selection and hidden-page input/focus filtering. Focused Linux scene input, UI routing, and JSON tests passed 3/3. Wii U/GX2 and PS3/RSX Engine configure/build checks passed for the tab changes earlier in this work session; these are compile/link checks only.
- Added the reusable `Proteus::project-library` host service. It scans direct child project folders, skips hidden folders, validates `proteus.project`, sorts entries, and persists the selected root. `ctest --test-dir build/proteus-gui --output-on-failure -R '^project_manifest$'` passed 1/1.
- Sourcing `~/.bashrc` exposed devkitPro, PS3DEV, NXDK, and Android NDK/SDK paths. CLI discovery selected the Wii U, PS3, and Android CMake toolchains documented in `docs/platforms/status.md`. `PSPDEV` was unset and the configured Vita SDK directory did not exist.
- The Workbench GUI target completed a fresh incremental build and link after the extracted scene-preview tab-rendering edit. The `project_manifest` CTest passed again (1/1).
- GitHub CLI could not reach `api.github.com` from the restricted shell. GitHub connector reads succeeded, but no remote branch or repository content was changed during this checkpoint.

# v0.0.22 Project Manager staged install and package consumer (2026-12-21)

- Configured `cmake --preset host-project-manager` and built the complete preset, including the CLI, Project Manager, and test executables.
- `ctest --test-dir build/proteus-project-manager -R 'project_manager_ui_smoke|project_manifest' --output-on-failure` passed 2/2. The standalone UI was also launched for four frames with SDL dummy video/audio drivers.
- Installed into the disposable build-tree prefix `build/staged-proteus-prefix`; launched its `bin/proteus-project-manager --frames 4` with dummy SDL drivers. The app resolved its scene and font resources from the install-relative `share/proteus/project-manager` directory.
- Configured, built, and ran a separate CMake consumer of `Proteus::project-library` from the staged `ProteusManager` package, supplying the separately built pinned host dependency prefix. This validates the exported include path and package targets; dependencies are not bundled into the manager prefix.
- This is host-only evidence. No Android APK, emulator, or device test was performed. The current Project Manager still links POSIX host project/build services and is not an Android frontend.

# v0.0.23 ScrollBox and Inspector authoring (2026-12-21)

- Rebuilt the Linux Engine scene, JSON, and SDL2 UI targets with the new ScrollBox runtime type. `scene_input_dispatch`, `scene_display_ui_routing`, and `scene_json_runtime_load` passed 3/3. Tests cover clipped pointer input, wheel scrolling and clamping, signal emission, horizontal/vertical axis settings, and serialized content bounds.
- The full native Workbench build completed after extracting the Inspector from `manager/gui/main.cpp` into `manager/gui/scene_inspector.cpp`; the GUI linked successfully. The complete CTest run passed tests 1–19 and 21–28, then the execution session was lost during `engine-native-build`. `project_manifest` initially caught removal of legacy Sprite2D model compatibility. Restoring that host-model type and rebuilding the test produced a 1/1 pass. The nested Engine build test remains incomplete.
- No GX2/RSX ScrollBox rendering or hardware behavior is claimed. Their equivalent clipping, scrollbar interaction, and text wrapping remain unfinished.

# v0.0.23 Project Manager rebuild follow-up (2026-12-21)

- Installed the freshly built Linux Engine into the disposable Proteus workspace prefix, reconfigured `host-project-manager`, and built the `proteus-project-manager` target.
- The first compile revealed that `project_library_screen.cpp` left its helper anonymous namespace open around all class member definitions. Closed the namespace and included ScrollBox/GamePad viewport nodes in the project UI feature requirement scan.
- `ctest --test-dir build/proteus-project-manager -R '^project_manager_ui_smoke$' --output-on-failure` passed 1/1. `ctest --test-dir build/proteus-project-manager -R '^project_manifest$' --output-on-failure` passed 1/1.
- The new Project Manager still does not contain a full SDK Manager screen or hand off to a self-hosted Project Editor. Those remain roadmap work; this result verifies the current library screen only.

# v0.0.23 Project Manager Editor handoff (2026-12-21)

- The Project Manager now starts the sibling `proteus-gui` with the selected
  project directory and closes its own window after spawn succeeds. Developers
  can override the Editor executable with `PROTEUS_EDITOR_EXECUTABLE`.
- `proteus-gui --project <directory>` selects the supplied project at startup;
  `--help` documents the option and nonexistent directories fail with status 2.
- `cmake --build build/proteus-project-manager --target proteus-project-manager -j2` passed.
- `cmake --build build/proteus-gui --target proteus-gui -j2` passed.
- The cross-process handoff was compile-verified; interactive launch from the
  Project Manager was not exercised in this headless session. It currently
  opens the Workbench Editor, not a self-hosted Engine/NodeUI Editor.

# v0.0.23 Theme propagation to GX2 and RSX (2026-12-21)

- `Gx2UiRenderer` and `RsxUiRenderer` now resolve the nearest inherited
  `NodeUI::theme` and apply its focus, normal/hover button, selected/unselected
  tab, and text colors. Per-node default colors remain in effect without a
  theme.
- `ninja -C build/engine/wiiu proteus-ui-gx2` passed with devkitPPC GCC/G++
  16.2.0 and the Wii U WUT toolchain.
- `ninja -C build/engine/ps3 proteus-ui-rsx` passed with PS3DEV PPU GCC/G++
  7.2.0 and the PS3 toolchain.
- Linux `proteus_scene_display_ui_test` built, and CTest
  `scene_display_ui_routing` passed (1/1).
- These are host test and console compile/link results. No Wii U or PS3 theme
  rendering, palette appearance, typography, spacing, or device input was
  visually verified. Panel styling and persistent theme resources remain open.

# v0.0.23 Node Inspector default sizing (2026-12-21)

- Added `make_default_scene_node` to the shared host project library. Newly
  authored UI nodes receive positive starting sizes, layout defaults, and
  per-type settings; 2D/3D nodes receive identity transforms.
- The Inspector uses the same defaults when changing a node type or invoking
  **Reset Properties**. A scene-root Control retains fill-parent anchors.
- Default reads in the Inspector no longer create serialized property entries;
  editing a field explicitly writes its override. Child insertion chooses a
  Control-family node under UI parents and a Node3D under 3D parents.
- The Inspector's project-relative resource picker is shared by TextureRect,
  MeshInstance3D, AudioStreamPlayer, and VideoStreamPlayer; an empty resource
  starts browsing in the project's `assets/` directory.
- Extended `project_manifest` assertions for Button, Panel, TabContainer,
  ScrollBox, TextureRect, CheckBox, Label, LineEdit, Wii U GamePad viewport,
  and 3D identity defaults.
- `cmake --build build/proteus-gui --target project_manifest_test proteus-gui -j2`
  passed. CTest `project_manifest` passed (1/1) with assertions for the
  per-type starting dimensions and identity transforms.

# v0.0.23 Panel style editing and native rendering (2026-12-21)

- Scene JSON now loads `Panel.background_color`, `Panel.border_color`, and a
  non-negative `Panel.border_width`. The Inspector edits all three properties.
- SDL2, GX2, and RSX draw Panel fills and four border edges. GX2/RSX select the
  nearest inherited Theme colors when a Theme is assigned; otherwise they use
  the Panel's authored colors. Theme border width overrides the Panel width.
- Linux `scene_json_runtime_load` and `scene_display_ui_routing` passed (2/2).
  The JSON test checks color/width loading and rejects a negative border width.
- Wii U `proteus-ui-gx2` and PS3 `proteus-ui-rsx` compiled and linked. These
  console results do not verify pixels or hardware behavior.
- The Workbench `proteus-gui` built, and `project_manifest` passed (1/1).

# v0.0.23 Serialized NodeUI theme overrides (2026-12-21)

- Scene JSON accepts `theme_override` and per-node theme color/spacing
  properties. Enabled overrides construct the shared runtime `Theme`; child
  controls inherit the nearest enabled override. The Inspector exposes these
  fields in a collapsed Theme section.
- Theme colors are validated as finite channels in the range 0 to 1; spacing
  and border width are constrained to 0 through 256. Invalid serialized values
  reject scene loading.
- `scene_json_runtime_load` now covers persisted theme creation and invalid
  color rejection and passed (1/1) on Linux. The Workbench `proteus-gui`
  rebuilt with the Inspector Theme section.
- Wii U `proteus-scene-json` compiled/linked with devkitPPC/WUT and PS3
  `proteus-scene-json` compiled/linked with PS3DEV PPU GCC 7.2.0. No console
  execution or visual test was performed.

# v0.0.23 GX Panel and console theme spacing (2026-12-21)

- Added the optional `Proteus::proteus-ui-gx` Engine target for GameCube/Wii.
  It walks the scene tree and draws Panel backgrounds and four border edges
  through the existing libogc GX 2D triangle adapter. Other Controls are
  containers only in this GX slice; this does not claim a complete GX NodeUI.
- `proteus-ui-gx` and an independent C++ Panel consumer compiled/linked in the
  existing GameCube and Wii SDK build trees with devkitPPC GCC 16.2.0. Both
  consumers are 32-bit big-endian PowerPC ELFs. No GX target binary was run
  and no console pixels were inspected.
- GX2 and RSX button text now uses `Theme.button_padding` to fit and clip labels
  to the inset button area. The updated `proteus-ui-gx2` and independent
  `proteus_gx2_ui_link_probe.elf` build/link with WUT/devkitPPC; the updated
  `proteus-ui-rsx` and `proteus_rsx_ui_link_probe` build/link with PS3DEV PPU
  GCC 7.2.0. No target renderer was executed.
- Linux `scene_display_ui_routing` passed (1/1) after the renderer changes.
- Added a roadmap for Project Manager feature status, terrain/environment
  rendering, Proteus Debugger, and an agent-friendly JSON CLI. The feature
  resolver command is now implemented; terrain and debugger work remains planned.
# Project feature status table (current work)

The Project Manager feature table now derives Required from the saved scene and
reports Linked only when the platform engine target is named inside a root
`target_link_libraries(...)` command. CMake comments and unrelated message text
do not count as links. Qualified `Proteus::target` and unqualified target names
are both accepted. Verified is a session-only marker set after a successful project build
for the current project, scene, and platform. It does not establish runtime or
hardware support, and the Linked check does not inspect targets declared in
subdirectories.

Verification for the Project Feature Status work: the Debug Ninja build for
`proteus-gui` passed. `project_manifest` passed after adding both the DRC and
input rows; its assertions cover comment/message false positives, unqualified
direct targets, DRC output required/unlinked on Wii U and ignored on Xbox 360,
and Wii U/Xbox 360 input-target resolution. The CLI rebuilt and
`project_features_cli_json` plus `project_manifest` passed (2/2). The CLI test
checks NodeUI/input requirements, direct SDL2 links, schema version, and that
read-only resolution does not claim a verified build. These checks do not
verify runtime rendering or console behavior.

## Read-only CLI scene validation (2026-12-22)

- Added `proteus scene validate --project PATH [--scene RELATIVE_PATH] --json`.
  It uses the shared manifest/scene loader and returns node counts, root
  identity, connection count, and structured JSON diagnostics on validation
  failure. It does not run CMake or project code.
- Reconfigured the Debug Workbench tree and rebuilt the native `proteus` CLI.
- CTest `scene_validate_cli_json`, `project_features_cli_json`, and
  `project_manifest` passed (3/3, 0.43 seconds). The scene CLI test validates
  the bundled Project Manager scene, a temporary malformed-JSON copy, and a
  scene with an unsupported signal connection.
- These are host validation checks; no target scene runtime or console renderer
  was exercised.

## Read-only CLI project inspection (2026-12-22)

- Added `proteus project inspect --project PATH [--platform PLATFORM] --json`.
  It validates the manifest and main scene, reports project metadata and scene
  counts, and optionally includes platform feature rows.
- Reconfigured the Debug Workbench build and rebuilt the native CLI. C++17
  syntax-only compilation also passed.
- Moved project initialization, feature resolution, scene validation, and
  project inspection into `manager/cli/project_commands.cpp`; `main.cpp` now
  retains dispatch and SDK/Workbench commands.
- CTest `project_inspect_cli_json`, `scene_validate_cli_json`,
  `project_features_cli_json`, and `project_manifest` passed (4/4, 0.50
  seconds). Coverage includes valid project metadata/scene, feature reporting,
  malformed JSON, unsupported scene signals, and malformed project manifests.
- All evidence is from the Linux host; no console behavior is implied.
# Debug protocol handshake slice (2026-12-22)

- Added the optional `proteus-debug-protocol` Engine library, built only when
  both `proteus-net` and `proteus-scene-json`/JsonCpp are available.
- Added target-side client and host accepted-session APIs. Host session accept
  consumes socket ownership, negotiates HELLO/WELCOME, and validates ordered
  log/performance frames; it rejects a mismatched token.
- Added `proteus_net_listen_on` for explicit address binding while preserving
  wildcard behavior in the legacy listener API. The loopback test now binds to
  `127.0.0.1`; Linux uses POSIX sockets. Wii U SDL2_net and PS3 libnet link
  probes include the API. SDL_net specific-address binding is explicitly
  unavailable because its API interprets a specific host as a remote connect.
- Added the native `proteus-debug-server` example with loopback default,
  environment-supplied token, single-peer telemetry output, and an explicit
  `--bind` option for another interface. Configured the Linux Engine with
  examples enabled and built the server. A one-second local startup smoke test
  reached the timeout rather than failing during bind or initialization.
- Full native Engine CTest passed 39/39 with the Linux POSIX TCP backend and
  loopback test enabled. Wii U and PS3 network/debug link probes also passed;
  their target applications were not run.

## Portable byte-order helpers (2026-12-22)

- Added `proteus/endian.h` with unaligned-safe 16/32/64-bit big- and
  little-endian reads/writes. The TCP framing adapters now share these helpers
  instead of keeping three separate header encoders.
- `endian_helpers_unaligned` checked exact serialized byte sequences and
  round-tripped all six widths/orders from non-aligned offsets. The full native
  Engine CTest suite passed 40/40.
- C link probes compiled and linked with devkitPPC for GameCube, Wii, and Wii U,
  and with PPU GCC for PS3. These are compile/link checks only; endian helpers
  need no runtime hardware test to validate the explicit byte sequences.

## Aligned Engine memory API (2026-12-22)

- Added `proteus/memory.h` C ABI and Engine-owned aligned allocation/free
  functions without relying on platform `posix_memalign` or `aligned_alloc`.
- The native `memory_aligned_alloc` test passed for pointer alignment and
  16/32/64/256/4096-byte boundaries, data write/read, zero-size allocation,
  invalid alignments, size overflow, and release. A C-only consumer configured
  against the staged Engine package, linked, and passed CTest.
- The GameCube, Wii, Wii U, and PS3 cross consumer probes compiled and linked.
  No target executable was run. GPU cache maintenance, memory heaps, and
  platform free-memory reporting are still not implemented by this helper.
- Reviewed the installed libogc, WUT, and PSL1GHT cache headers against the GX,
  GX2, and RSX texture upload paths. Added
  `docs/engine/memory-cache-coherency.md`: renderers use backend-specific
  operations, but PS3 PPU-to-RSX visibility is not established by the local
  PSL1GHT API surface or compile/link probes. No generic cache API was added,
  and no hardware cache behavior is claimed.
- Rechecked the native Engine build with `ninja -C build/engine/linux -j2`
  (already up to date). CTest ran 41 tests: 40 passed and
  `network_tcp_framing` was blocked by sandbox loopback permissions. Re-running
  that test with the reviewed network permission passed 1/1, so all 41 test
  cases passed across the two invocations.
- Linux schema tests pass, covering HELLO round trips, bounded output buffers,
  accepted and rejected protocol/token negotiation, log and performance
  round-trips, invalid severity and memory-budget checks, unknown JSON keys,
  and malformed JSON. The Linux TCP loopback test passed client/server
  HELLO/WELCOME, log and performance exchange, and token refusal
  (`network_tcp_framing`, 1/1).
- Wii U (devkitPPC/WUT) and PS3 (PPU/PSL1GHT) debug protocol compile/link probes
  passed. These are cross-link results only; no target was executed and no
  device-to-device networking was tested.
- Pairing tokens are transmitted as plaintext over TCP. This slice has no TLS,
  cryptographic peer authentication, listener scheduler, timeout handling,
  reconnect, or debugger UI. The target-side client sends the defined
  telemetry messages synchronously; it does not sample Engine state itself.

## v0.0.24 current source Engine cross-build sweep (2026-12-22)

- Rebuilt the existing Engine profiles from the current source with `cmake
  --build build/engine/<profile> --parallel 2`. Android arm64, GameCube, Wii,
  Wii U, PS3, 3DS, and Switch builds completed. The Wii U profile rebuilt GX2
  UI/scene consumers; PS3 rebuilt RSX UI and installed-consumer probes. These
  are compile/link checks, not target execution or hardware rendering tests.
- The NXDK-based `xbox-sdl232-engine-20261220` profile also completed. It built
  `proteus-engine` and `proteus-ui-sdl2` static archives against the local NXDK
  and workspace SDL2 profile. The build emitted compiler warnings for the
  NXDK `__STDC_NO_THREADS__` override and duplicate `alloca` macro. It did not
  build an Xbox sample or prove runtime behavior; image, mixer, font, network,
  and FFmpeg support were unavailable in that profile's configure output.
- Vita rebuild failed during CMake regeneration because the cached compiler
  paths do not exist and the shell's `VITASDK` root has no compiler. After
  sourcing the current shell configuration, PSP and Vita compiler probes both
  remained absent. These profiles were not built. No SDK installation or
  modification was attempted.
- The 3DS Engine builds, but configuration reports no SDL2 support target, so
  this result does not establish the 3DS SDL runtime or Simple Sample build.
  Android was rebuilt as an Engine library; this was not an APK build. No
  console or mobile binary was executed.
- Installed the current Linux Engine to `/tmp/proteus-current-engine`, then
  configured and built `templates/proteus-game-testbed` against that installed
  package in `build/testbed-linux-current`. Its four-frame SDL dummy-driver
  menu run passed, loaded the sample icon, and started the WAV path.
- Installed the refreshed Wii U and PS3 Engine packages into separate `/tmp`
  prefixes, configured the same Simple Sample with the public Proteus
  dispatcher, and compiled/linked the Wii U ELF and PS3 PPU executable. Wii U
  CMake warned that SDK SDL2_image/SDL2_net shared targets are converted to
  static targets; both links succeeded. Neither executable was run.
- The host Project Manager build preset completed. Its first full CTest run
  exposed that the nested Engine smoke configure omitted `PROTEUS_PLATFORM`,
  selecting SDL_net, whose backend rejects a specific loopback bind. Added an
  explicit Linux profile to that nested configure, which selects the POSIX
  backend. The focused configure/build/test chain passed 3/3, and the complete
  Project Manager suite then passed 34/34, including nested Engine tests and
  TCP loopback. A direct rerun of the nested Engine suite passed 43/43.

## v0.0.25 GX NodeUI control expansion (2026-12-22)

- Extended `proteus-ui-gx` from Panel backgrounds/borders to Button normal,
  hover, and focused states, CheckBox state and caption, Label text,
  TextureRect image/aspect modes, TabContainer header/name rendering, and
  ScrollBox clipping with scrollbars. It uses optional Engine image and TTF
  targets, retains uploaded textures by scene node, and releases resources when
  nodes disappear. Focused controls receive a visible two-pixel dark-red ring.
- `cmake --build build/engine/gamecube --parallel 2` and
  `cmake --build build/engine/wii --parallel 2` passed, including each GX UI
  link probe. Installed each Engine to an isolated `/tmp` prefix, configured
  `engine/tests/consumer` against the installed package with the public
  Proteus toolchain, and linked the independent GX UI C++ consumer for both
  targets. The first consumer configure selected the workspace package instead
  of the requested temporary package; setting `ProteusEngine_DIR` explicitly
  selected the intended installed package and both checks passed.
- No GameCube/Wii target was run. Texture upload pixels, text legibility,
  focus contrast, clipping, and scroll interaction still require runtime
  validation on an emulator or hardware.
- CMake installation exports `Proteus::proteus-ui-gx`. The installed consumer
  selector in `engine/tests/consumer/CMakeLists.txt` now has a dedicated GX UI
  mode, and it linked the installed GameCube and Wii packages as ELF consumers.
  The package was selected through explicit `ProteusEngine_DIR`; relying on
  workspace package discovery selected a different installed prefix and
  correctly failed because that older package did not export the GX UI target.

# v0.0.34 Engine-rendered Project Editor viewport (2026-12-22)

- Replaced the process launch of sibling `proteus-gui` with an in-window
  transition from `proteus-project-manager` to the Engine-rendered Project
  Editor. `--open <project>` covers the transition; `--editor <project>` starts
  directly in the Editor.
- The screen loads the metadata-selected `.scene.json`, draws its supported 2D
  NodeUI tree with `Sdl2UiRenderer`, routes Button/LineEdit signals to Output,
  and reads visible root entries through the shared project resource-listing
  service. The Inspector remains static, the file panel is not expandable, and
  3D mesh preview is not implemented in this screen.
- The first stricter handoff run exposed a real lifecycle bug: the Manager and
  Editor renderers share process-wide TTF state, and destroying the Manager
  renderer after opening the Editor closed its font. Destroying the Manager
  screen before constructing the Editor resolves it; a failed Editor setup
  recreates the Manager screen.
- `cmake --build build/proteus-project-manager --target
  proteus-project-manager --parallel 2` passed. Focused CTest
  `project_manager_ui_smoke` and `project_manager_engine_editor_handoff` passed
  (2/2) with SDL dummy video/audio drivers. This validates Engine draw execution
  and transition flow, not visual layout on a desktop display.
- The complete nested Engine suite passed 42 tests; its loopback network test
  was explicitly skipped because the sandbox prohibits socket binds. The
  test returns CTest's configured skip code only for permission-denied bind
  failures; other network errors still fail.
- The complete Project Manager suite passed 35/35, including its nested Engine
  build and CTest steps. The nested suite reports the same one loopback test as
  skipped in this restricted environment.

# v0.0.35 Runtime Scene Tree selection (2026-12-22)

- Added a Scene Tree `ItemList` populated from the loaded runtime scene, keeping
  its row-to-node mapping for visual and non-visual node types. Selection
  updates Inspector name, class, UI position/size, and applicable media path.
- The first build against the workspace Engine prefix failed because that
  installed package did not yet expose `ItemList`. Rebuilt and installed
  `build/engine/linux`, then clean-rebuilt the Project Manager to avoid stale
  objects after replacing the Engine package. This also eliminated startup
  crashes from the partial rebuild.
- `cmake --build build/proteus-project-manager --target clean` followed by
  `cmake --build build/proteus-project-manager --target proteus-project-manager
  --parallel 2` passed. The SDL pointer event and Inspector save coverage are
  recorded in `project_editor_scene_tree_inspector_save` below.

# v0.0.36 Editable NodeUI geometry Inspector (2026-12-22)

- Added Position and Size LineEdit fields and an Apply & Save button for
  selected NodeUI scene nodes. Parsing rejects trailing text, non-finite values,
  negative sizes, and values over the documented bound. Saving updates the
  runtime scene and the host `SceneDocument` through its validated temporary
  file plus rename path; non-geometry fields and signal connections are kept.
- Expanded the Editor interaction test to copy the Simple Sample into a unique
  temporary directory, select `PlayerName`, edit both fields through synthetic
  SDL mouse/text events, click Apply & Save, reload the JSON document, and check
  the persisted values. It then submits malformed input and confirms the valid
  document remains unchanged.
- `cmake --preset host-project-manager`, the Project Manager and Inspector test
  target builds, and focused CTest for Manager startup, Editor handoff, and
  Scene Tree/Inspector save passed (3/3). Tests run with SDL dummy drivers and
  do not establish desktop visual quality or console UI behavior.

# v0.0.37 Inspector schema and save-backed undo/redo (2026-12-22)

- Defined NodeUI geometry descriptors for position and size and use them to
  create Inspector labels and LineEdit controls.
- Added Undo/Redo buttons backed by the existing bounded `SceneHistory`.
  Candidate scene documents are saved before replacing runtime node geometry
  and history state, so a failed save does not move the history cursor.
- The Editor interaction test now clicks Undo and Redo, reloads the temporary
  project scene after each operation, verifies restored values, and checks that
  the Editor still renders the final scene. The focused CTest selection,
  Manager smoke, and handoff suite passed (3/3).

# v0.0.38 Inspector content and resource properties (2026-12-22)

- Added generated controls for Button/Label text, CheckBox state, Label wrapping,
  LineEdit text/placeholder/editable, and project-relative resource paths for
  TextureRect, MeshInstance3D, AudioStreamPlayer, and VideoStreamPlayer.
- Resource paths are validated as project-relative regular files. Parent
  traversal, absolute paths, missing/non-file resources, and symlink escapes
  are rejected; empty paths clear a resource. A bad field prevents the full
  document save and leaves runtime/history unchanged.
- Scene synchronization and save-backed undo/redo now cover these types. The
  SDL interaction test checks texture path edits and traversal rejection,
  Button/Label text, Label Boolean state, LineEdit text/placeholder/editable state,
  geometry edits, Undo/Redo, and reloaded scene data on a temporary sample.
- `cmake --build build/proteus-project-manager --target proteus-project-manager
  proteus-project-editor-selection-test --parallel 2` passed. Focused
  `project_editor_scene_tree_inspector_save` passed (1/1), then the complete
  Project Manager suite passed (36/36), including nested native Engine
  configure/build/test checks. The first full run had one transient
  `sdk_portlib_root_order` failure; it passed in isolation and on the clean
  full-suite rerun. Desktop visual interaction remains unchecked. No console
  runtime or media decoding claim follows from storing a resource path.

# v0.0.39 Control layout and state Inspector (2026-12-22)

- Extended the Engine-rendered Project Editor Inspector to NodeUI position,
  size, anchors, offsets, custom minimum size, enabled state, horizontal and
  vertical expansion, and inherited node visibility. Added CheckBox caption
  and checked state plus LineEdit maximum length. Fields continue to use
  save-backed scene history and runtime synchronization.
- Anchors accept only normalized values in [0,1]. Offsets and dimensions are
  finite and bounded; size/minimum dimensions are nonnegative. LineEdit maximum
  length accepts integers from 0 to 1,000,000. Malformed input leaves the
  document unchanged.
- Inspector row spacing compacts from 33 to 28 logical pixels as the window
  height shrinks; explanatory text is hidden when it would not fit.
- The SDL interaction test saves anchors, offsets, minimum size, enabled and
  expansion state, visibility, CheckBox state/caption, and LineEdit length. It
  verifies anchor range rejection and save-backed undo/redo for representative
  properties, then renders after resizing 1280x820 → 1280x720 → 1280x820.
  These are synthetic input and render-execution checks, not a desktop visual
  review.
- `cmake --build build/proteus-project-manager --parallel 2` reported no work
  after the focused targets were built. The complete Project Manager CTest
  suite passed (36/36), including native Engine configure/build/test checks.

# v0.0.40 Scrollable Inspector and field validation (2026-12-22)

- Generated Inspector property rows now live in a vertical Engine `ScrollBox`.
  Rows are allocated to the selected node schema; there is no 13-field
  truncation. Apply, Undo, and Redo stay outside the scrolling region.
- Invalid values show wrapped dark-red error text below the affected field.
  The row expands, the ScrollBox reveals the error when necessary, and text or
  Boolean edits clear stale error state. Failed validation still leaves the
  saved scene, runtime node, and history unchanged.
- The SDL interaction test verifies validation state after invalid anchors and
  a project-escaping resource path, renders while an error is present, verifies
  correction clears the error, and then continues through property editing,
  history, and window resize checks. This checks UI construction/render
  execution; scrollbar thumb/wheel behavior and error readability still need
  manual visual review.
- `cmake --build build/proteus-project-manager --parallel 2` passed, followed
  by the complete Project Manager suite (36/36), including native Engine
  configure/build/test checks.

# v0.0.41 Engine Editor Theme editing (2026-12-22)

- Added the existing scene Theme override schema to the Engine-rendered
  Inspector: six RGBA colors plus border width, general padding, and button
  padding. Enabling an override creates default tokens and reuses any
  previously serialized token values. Disabling resets the runtime override;
  token properties remain in the document for later re-enabling.
- Theme colors validate four normalized channels in [0,1]. Spacing values
  validate finite values in [0,256]. Runtime Theme state is restored with
  scene Undo/Redo.
- The SDL Editor interaction test enables a root theme override, scrolls to the
  text color and padding fields using wheel input, edits both, rejects a
  non-normalized color with field feedback, corrects it, and verifies
  serialized values plus Undo/Redo. The complete Project Manager suite passed
  (36/36), including native Engine configure/build/test checks. This does not
  verify theme pixels or console renderer parity.

# 2026-12-22 — SDL2 LineEdit clipping and Project Editor visual check

- Configured `engine` in `build/engine/ui-lineedit-clip` with
  `PROTEUS_ENGINE_BUILD_TESTS=ON` and `PROTEUS_ENGINE_ENABLE_GLTF=OFF`. The
  sandbox could not fetch cgltf and no local cgltf checkout was present, so
  the unrelated optional importer was disabled for this UI verification.
- Built the Engine, installed it into the local `build/proteus-workspace`
  Linux overlay, rebuilt the Project Editor interaction test, and captured its
  1280x820 SDL software-rendered output using
  `PROTEUS_EDITOR_TEST_SCREENSHOT=/tmp/proteus-editor.bmp`.
- The screenshot showed theme color values painting into the Inspector
  scrollbar. `Sdl2UiRenderer` now clips LineEdit text, selection, and caret to
  each control while intersecting with the parent ScrollBox clip. Theme labels
  were shortened to fit the Inspector column. Manual screenshot inspection
  confirmed text stays inside its field. Full horizontal cursor scrolling for
  long field values remains open.
- Engine CTest: 42 passed, 1 skipped. The network loopback test is skipped
  because SDL_net cannot create a socket in this sandbox; the skip is explicit.
  This does not verify network behavior outside the sandbox.
- The Project Editor screenshot-backed interaction test passed under SDL's
  dummy video/audio drivers. The capture is generated only when the environment
  variable is set and is not stored in the repository.
- Rebuilt the full native Manager/Project Manager tree in
  `build/proteus-project-manager`; its complete CTest suite passed 36/36,
  including the editor handoff, Inspector save, and native Engine checks.

# 2026-12-22 — Focused LineEdit horizontal scrolling verification

- Updated the SDL2 LineEdit draw path to calculate a horizontal offset from
  the UTF-8 cursor position, crop the cached text texture, and shift selection
  and caret drawing by the same amount. No state is cached across edits.
- Rebuilt the Engine UI target and reran Engine CTest: 42 passed, 1 skipped
  because socket creation is unavailable in this sandbox. Optional glTF
  remained disabled in this build because the cgltf fetch is unavailable.
- Reinstalled the Engine into the local Linux workspace overlay and rebuilt
  `proteus-project-editor-selection-test`. The test moved to the end of a long
  Inspector color value, asserted light text pixels near the field's right
  edge, and passed. A fresh 1280x820 SDL dummy-driver capture showed the final
  digits visible while the value remained clipped to the field.
- Rebuilt the full native Workbench tree and reran its three UI-focused CTest
  cases (`project_manager_ui_smoke`, `project_manager_engine_editor_handoff`,
  and `project_editor_scene_tree_inspector_save`): 3/3 passed.
- A second complete Workbench CTest run was interrupted during slow SDK
  fixtures. The focused Editor test and full Engine suite completed; this run
  is not recorded as a complete Workbench-suite pass.
- Console renderer behavior, IME composition, and Unicode cursor pixel
  behavior remain unverified.

# 2026-12-22 — Console LineEdit metrics and PS3 SDL2 2.32.10 + SDL2_ttf

- Added `proteus_ttf_measure()` using SDL_ttf's UTF-8 size API. GX, GX2, and
  RSX LineEdit rendering uses measured codepoint-prefix widths for the caret
  and selection; when a target has no TTF target, the renderer uses a bounded
  approximate width so it does not gain an unresolved TTF symbol. Native tests
  cover UTF-8 byte offsets, TTF measurement, and the no-TTF fallback. The two
  focused tests passed; the pre-existing complete Engine suite had passed 41
  tests with the sandbox-only TCP loopback test skipped.
- Built the PS3 static SDL2_ttf 2.24.0 archive from pinned upstream commit
  `2a891473eaf05ba1707a4b7913e6c4db7de7458a`, using PS3DEV PPU GCC 7.2.0,
  FreeType 2.4.3 and zlib from the PS3DEV portlibs, and staged it under the
  ignored `build/port-probes/sdl2-ttf-2.24.0/ps3-sdl232-static-install` prefix.
  The build used `BUILD_SHARED_LIBS=OFF`, HarfBuzz and samples disabled, and
  `FREETYPE_INCLUDE_DIR_ft2build` set to the PPU portlibs include root. This
  PS3SDK layout has `ft2build.h` in `portlibs/ppu/include` while the remaining
  FreeType headers are under `include/freetype2`; initial upstream CMake
  discovery omitted the first directory. Building the static target also
  avoids an upstream export that incorrectly declared `SDL2_SHARED=ON` for a
  static PS3 archive.
- Added target FreeType discovery before loading SDL2_ttf CMake configs because
  the upstream 2.24.0 export references `Freetype::Freetype` without creating
  that imported target. With both explicit config paths, the Proteus Engine
  configured against workspace SDL2 2.32.10 and SDL2_ttf 2.24.0, compiled its
  TTF adapter and RSX UI library, and linked `proteus_rsx_ui_link_probe` as a
  static big-endian PPU ELF. `proteus_sdl2_portlib_test` also linked as a
  static PPU ELF against the same SDL2 2.32.10 package and its geometry API.
- Reconfigured with local SDK presets and built focused LineEdit link probes:
  `proteus_gx_ui_link_probe.elf` for GameCube and Wii (devkitPPC GCC 16.2.0),
  `proteus_gx2_ui_link_probe.elf` for Wii U (devkitPPC GCC 16.2.0), and
  `proteus_rsx_ui_link_probe` for PS3 (PS3DEV PPU GCC 7.2.0). All four are
  statically linked, big-endian PowerPC artifacts. These confirm compilation
  and static linkage only; no console/emulator rendering test was run.
- The PS3 SDK-installed SDL2 remains version 2.0.13 and has no SDK-installed
  SDL2_ttf config. The SDL 2.32.10/SDL2_ttf 2.24.0 packages above are
  Proteus-owned build probes only; nothing was installed into PS3DEV. No PS3
  executable was run, so font glyph output, geometry pixels, audio, and
  hardware input remain unverified. The Engine probe build disabled optional
  runtime scene JSON because this restricted shell could not fetch JsonCpp.

# 2026-12-22 — Wii TCP transport and Project Manager readiness check

- Reconfigured the existing Wii Engine build against `/opt/devkitpro` and
  built `proteus_net_link_probe.elf` with the new libogc/lwIP adapter. Then
  built the existing `proteus_debug_protocol_link_probe.elf` against that
  transport and the SDK JsonCpp package. These are PPU compile/link results;
  neither target ELF was executed and no Wii network connection was made.
- `cmake --build build/proteus-project-manager --parallel 2` reported no work
  to do. The Project Manager's three UI-focused tests passed: startup, project
  Editor handoff, and scene-tree/Inspector save. A full-suite run reported
  tests 1 through 25 of 36 passing before the runner session ended without a
  final summary; it is not recorded as a complete-suite pass.
- SDL GameController remains Proteus's portable controller surface. The
  native SDL2 dependency recipe now explicitly requests joystick support;
  SDL 2.32.10's Windows build compiles XInput support when the joystick backend
  and XInput headers are present. No Windows build/device test has been run.

# 2026-12-22 — Debug protocol v2 authentication

- Raised the debug protocol version to 2. HELLO no longer serializes the local
  pairing secret. A host OS-generated 32-byte nonce is followed by an
  HMAC-SHA256 client proof, an HMAC-authenticated accepted WELCOME, and
  HMAC-protected log/performance frames bound to type and sequence. The TCP
  stream is not encrypted; telemetry content remains visible to network
  observers. Unsupported server RNG platforms fail closed.
- Added an HMAC-SHA256 RFC 4231 test vector. The focused native tests
  `debug_protocol_schema` and `debug_hmac_sha256_rfc4231` passed 2/2.
- Built the native protocol test, loopback test, and debug-server example.
  Ran `network_tcp_framing` outside the sandbox after local bind was permitted;
  the challenge handshake, server proof, log/performance MACs, and wrong-secret
  refusal passed 1/1.
- Rebuilt the Wii and Wii U debug-protocol link probes with HMAC support; both
  statically linked. Enabled the existing cross-build probe options in the PS3
  Engine cache and linked `proteus_debug_protocol_link_probe` as a static
  big-endian PPU ELF. No console target was executed.
- Timeouts, redaction, transport encryption, GUI integration, and
  a runnable Wii/Wii U companion app remain open.

# 2026-12-22 — Desktop debug protocol simulator

- Added `proteus-debug-simulator`, an installable Linux CLI fixture that
  authenticates with protocol v2 and sends one synthetic log and performance
  sample. It does not collect Engine telemetry or act as the Workbench viewer.
- Built the debug server and simulator, installed the Engine to the disposable
  `/tmp/proteus-debug-install` prefix, and launched the installed executables
  as separate processes over loopback. The server authenticated the simulator,
  printed both records, and observed the client disconnect. Exit status was 0.
- The protocol's standalone loopback test also passes 1/1 outside the sandbox.
  It now also sends valid log JSON without an HMAC after authenticating and
  confirms the server rejects the frame. No LAN connection, encryption,
  console runtime, or GUI integration was tested in this slice.
- Added a 120 telemetry-frame/second session cap. The loopback test accepts
  120 authenticated log/performance frames within the rate window and confirms
  the next frame is rejected with the rate-limit result. Focused protocol,
  HMAC, and loopback tests pass; timeout and redaction handling remain open.

# 2026-12-22 — Workbench source organization

- Extracted reusable ImGui text editing, default theme, SDK/profile display,
  feature indicator, project naming, and scene helper functions from the
  1,877-line GUI entry point into `manager/gui/gui_helpers.*`, exposed through
  the `Proteus::gui-common` static library target. Project Manager and Editor
  frontends can link the shared theme, field, and project helper code. The
  panels and frame loop remain in `main.cpp` for later focused extraction.
- `cmake --build build/proteus-gui --target proteus-gui --parallel 2`
  completed, including the extracted helper translation unit and final GUI
  link. This verifies compilation/linking only; the UI was not opened here.
- The Workbench CTest harness configured the standalone Engine build; its
  direct `cmake --build build/proteus-gui/engine-native --parallel 2` build
  completed, then `ctest --test-dir build/proteus-gui/engine-native
  --output-on-failure` passed 46/46. The manager's enclosing CTest session was
  initially interrupted during its redundant Engine build step. A clean
  Workbench rerun excluding only those redundant `engine-native-build` and
  `engine-native-test` wrapper cases passed 31/31; the standalone Engine
  build and all 46 Engine tests passed separately.
- Installed the Debug manager to `/tmp/proteus-organization-install` and ran
  both installed `proteus --help` and `proteus-gui --help`; both returned 0.
  This validates a disposable local install and startup, not a system-wide
  installation or interactive display session.

# 2026-12-22 — Installed Project Manager to Linux sample workflow

- Used the installed CLI in a fresh `/tmp` directory to create a project with
  `proteus --init --title 'Proteus Smoke'`; it wrote `proteus.project`, the
  CMake starter, scene, and sample assets.
- Configured `PROTEUS_WORKSPACE` to a separate temporary workspace. Copied the
  repository's dependency prefix with its matching stamp into that workspace,
  then ran `proteus engine-project-build linux --name proteus-app --source
  /tmp/proteus-project-smoke.pOqMRj --jobs 2 --engine-option
  -DPROTEUS_ENGINE_ENABLE_GLTF=OFF`. The command built and installed the Engine
  and starter app; the installed `proteus_app --frames 1` exited 0 with SDL
  dummy video/audio drivers and reported the project scene and sample music.
- An uncached default run could not fetch JsonCpp/SDL2 or cgltf because this
  environment cannot resolve `github.com`. The successful run used the
  already-built native dependency prefix and disabled optional glTF for this
  starter build. It therefore verifies the installed Linux CLI workflow with
  prepared dependencies, not an offline first install or the default glTF
  dependency fetch. The temporary project/workspace are outside the checkout.
- The initial attempt to use the default `~/.local/proteus` workspace also
  failed under the restricted filesystem policy while the CLI copied its
  bundled toolchain there. The explicit temporary `PROTEUS_WORKSPACE` run
  passed, so the first result was an environment write restriction rather than
  a project-source failure. A normal user-owned workspace remains the intended
  install path.

# 2026-12-22 — Project-driven Engine feature selection

- Made Engine tests and examples opt-in in a normal Engine configure. The
  Engine presets already used these settings, and the Workbench CTest fixture
  explicitly enables both where it needs them. This keeps routine user Engine
  builds from compiling host-only test/example executables.
- `engine-project-build` now reads a Proteus project's main scene and enables
  glTF, Box2D, Bullet, and FFmpeg only when their corresponding scene features
  are required. Explicit `--engine-option` values still take precedence.
  `engine-sample-build` uses the bundled testbed scene to select those same
  optional components.
- Reinstalled the updated Manager to the temporary prefix, initialized a
  fresh project, and ran `engine-project-build` without any Engine options.
  The CLI reported glTF/Box2D/Bullet/FFmpeg disabled from the project scene;
  the fresh CMake cache confirmed tests/examples and all four optional
  components were `OFF`. Engine
  and project compiled and installed, and the installed app exited 0 with SDL
  dummy drivers after one frame. The native dependency prefix was copied with
  its existing matching stamp; no network fetch was needed. Projects using
  optional components still need their pinned sources available or network
  access on their first build.

# 2026-12-22 — Workbench theme and icon toolbar

- Added red hover/active input states, text selection, keyboard navigation, and
  resize-grip colors to the default charcoal/red theme.
- Replaced the Scene Tree add/save text buttons and Project Editor build/run/
  export buttons with compact vector icons and descriptive hover/focus
  tooltips. Added Scene Tree sibling reorder, indent, and outdent controls, and
  Ctrl+S scene saving. Updated the Workbench UI audit to describe the current
  ImGui scene preview and its remaining gap from a live Engine viewport.
- `cmake --build build/proteus-gui --target proteus-gui --parallel 2`
  reconfigured and compiled the GUI helper, scene preview, scene inspector,
  and main screen, then linked `proteus-gui` successfully. The new
  `gui_helpers` CTest covers sibling movement, indent/outdent, selection path
  updates, and boundary checks; it passed 1/1. No interactive screenshot or
  input session was run.

## PS3 SDL2 provider and console Engine/glTF compile (2026-12-23)

- Inspected PS3Dev SDL2 2.0.13: `ppu-nm` found no `SDL_RenderGeometry`. The
  staged Proteus PS3 SDL2 2.32.10 archive exports `SDL_RenderGeometry`. The
  2.0.13 RenderGeometry backport is not implemented.
- Added `PROTEUS_SDL2_PROVIDER=auto|sdk|overlay` and optional
  `PROTEUS_SDL2_ROOT`. Auto keeps SDK-first discovery unless SDK SDL2 is
  missing or older than 2.0.18 and the overlay has SDL2 2.0.18+. The Editor
  Build Settings combo and `proteus engine-build --engine-option` accept the
  provider. Cross-compile `find_package` still searches SDK roots first, so
  FindSDL2 now pins `SDL2_DIR` to the selected package.
- Focused CTest: `find_sdl2_target_prefix`, `ps3_sdl2_ps3dev_relocation`, and
  `ps3_sdl2_provider_selection` passed.
- Staged the existing PS3 SDL2 2.32.10 install plus previously built
  SDL2_image 2.8.4 and SDL2_ttf 2.24.0 into
  `~/.local/proteus/platforms/ps3`. Vendor SDK files were not modified.
- `proteus engine-build` with glTF enabled compiled and installed Engine
  libraries for GameCube, Wii, Wii U, and PS3. GameCube/Wii/Wii U kept SDK
  SDL2. PS3 auto-selected overlay SDL2 2.32.10. Each prefix now contains
  `libproteus-gltf.a` and `libproteus-scene-gltf.a`. This is compile/install
  evidence only; no console executed a glTF load.
- PS3 UI compile initially failed because GCC 7.2/newlib lacks
  `std::to_string` and `std::snprintf`. `engine/src/ui/sdl2.cpp` now formats
  cache keys with `::snprintf`.
- GameCube still reports no supported network transport, so
  `proteus-debug-protocol` is not built there. Raylib was not found on these
  four console toolchains.

## Engine-backed Editor viewport and Simple Sample export (2026-12-30)

- Added the `host-engine-gui` CMake configure/build preset for the separate
  Engine-backed Project Manager. It uses the staged native Engine package at
  `build/proteus-workspace/platforms/linux`, builds the CLI and Project Manager,
  and keeps the ImGui Workbench frontend off. The preset configure and complete
  target build passed.
- The Editor now loads the project's main scene into its NodeUI viewport and
  edits that same serialized scene. The Scene Tree can add Label, Button,
  TextureRect, Panel, CheckBox, and LineEdit nodes; Inspector changes, canvas
  move/resize, save, Undo/Redo, and remove-child operations are covered by
  `project_editor_scene_tree_inspector_save`. A captured SDL software-rendered
  viewport showed the sample mascot in its TextureRect.
- The Simple Sample export initially failed scene parsing because its
  TextureRect used unsupported `aspect_mode: keep_centered`; the loader's
  accepted value is `centered`. Fixed the authored scene and Editor default.
  Also changed no-argument sample startup to the authored menu and aligned its
  scene path with exported `scenes/main.scene.json`.
- `proteus export-desktop linux --name simple-sample-alpha-check --source
  templates/proteus-game-testbed --option
  -DProteusEngine_DIR=build/proteus-workspace/platforms/linux/lib/cmake/ProteusEngine`
  configured, built, and created an export folder. Running the exported
  executable with SDL dummy video/audio and `--menu --frames 2` loaded the
  scene, selected the software renderer, and started the menu WAV. This is a
  Linux host smoke only; it does not prove rendered pixels, console execution,
  or physical-device support.
- The focused Workbench/sample CTest set passed 5/5:
  `project_manager_ui_smoke`, `project_manager_engine_editor_handoff`,
  `project_editor_scene_tree_inspector_save`, `external_cmake_pipeline`, and
  `project_manifest`. The manifest test explicitly uses the source checkout as
  `PROTEUS_DATA_DIR` so a stale user-installed Proteus resource tree cannot
  supply older sample assets.
- The full 38-test CTest run passed through test 36 (`engine-native-configure`)
  and started `engine-native-build`, but the runner did not return the final
  result stream. Tests 37–38 are therefore not recorded as passed. The dual
  Runtime/Workbench alpha gate remains open; Wii U hardware validation and the
  remaining Workbench workflows are still required.

### Follow-up

- Add viewport pan/zoom, grid and snapping, selection handles for anchors,
  keyboard shortcuts, and a clearer node picker; the current canvas is a fixed
  640×410 2D view with direct move/resize.
- Add add-node support and Inspector fields for containers, ItemList,
  TabContainer, ScrollBox, and resource-backed audio/mesh nodes, plus a signal
  connection editor. Runtime node support alone does not make those nodes
  editable in the Project Manager.
- Run the real project export on Wii U and PS3 SDK profiles, then validate
  scene startup and image decoding in an emulator/device. Keep compile/link,
  package, emulator, and hardware results separate.
- Complete the M10 alpha checklists with runtime C ABI/package evidence and
  Workbench CLI/GUI parity before considering downstream Godot work.

## Editor Inspector, ImGui tools, and standalone Toolchain packaging (2026-12-30)

- Added an Engine `ColorRect` scene node with JSON RGBA parsing and native
  SDL2/GX/GX2/RSX draw paths. The Engine `linux` preset built and installed its
  package into the disposable `build/proteus-workspace/platforms/linux`
  prefix. This is a native compile/package result, not console output evidence.
- Added Editor-owned Inspector component descriptors for Node, NodeUI, Theme,
  Panel, ColorRect, Button, CheckBox, Label, LineEdit, TextureRect, and the
  supported media/mesh resource nodes. Inspector state remains in the Editor;
  runtime nodes contain authored scene properties only. Added ColorRect RGBA
  picker/swatch controls, a navigable/filterable project file panel, project
  root resource browsing, and image-only Quick Select in the Engine-backed
  Project Editor.
- Added matching ImGui workflows: project file folder navigation/filtering,
  TextureRect Quick Select, and ColorRect color editing/preview. ImGui remains
  the desktop frontend renderer; the Engine-backed Editor uses Engine NodeUI.
  The ImGui viewport remains a custom ImDrawList scene preview rather than using
  the Engine renderer.
- Built the native ImGui `proteus-gui` target successfully. Built the
  Engine-backed `proteus-project-manager` and
  `proteus-project-editor-selection-test` targets successfully after updating
  and installing the Engine package.
- Added a standalone CMake project for `proteus-toolchain/`. Configured,
  installed, then used its installed `toolchains/Proteus.cmake` to configure
  and build an independent native Linux consumer in `/tmp`; this confirms the
  initial relocatable bundle and independent configure/build path.
- Began removing Engine CMake parent-checkout assumptions. `engine/CMakeLists.txt`
  now resolves modules from an explicit or installed Toolchain root and accepts
  an SDK Manager supplied native dependency prefix when the Manager checkout's
  dependency bootstrap file is not present. Copied `engine/` to `/tmp`,
  configured it against the installed Toolchain and supplied host dependency
  prefix, built the Engine libraries, and installed the Engine CMake package.
  glTF was explicitly disabled because the pinned cgltf source was not cached
  in the copied checkout and network access was unavailable; the failed first
  attempt tried the ordinary configured FetchContent source step and did not
  obtain source.
- The first Engine package rebuild exposed stale consumers because ColorRect
  was inserted in the middle of the public NodeType enum. Moved the new tag to
  the end to preserve existing tag values, then rebuilt and reinstalled the
  Engine and relinked the Project Manager. Reordered Editor component
  controllers so the existing Inspector field layout remains stable.
- The focused CTest set then passed 3/3:
  `project_manager_ui_smoke`, `project_manager_engine_editor_handoff`, and
  `project_editor_scene_tree_inspector_save`. The ImGui GUI and standalone
  Toolchain external-consumer builds also passed as recorded above. No remote
  repositories or GitHub releases were created. The local GitHub CLI reports
  its saved credential is invalid.

## ImGui texture viewport, component artifacts, and branch sync (2026-12-30)

- Updated the ImGui viewport to decode project-root `TextureRect` assets with
  SDL2_image and render cached textures through both SDLRenderer2 and OpenGL3.
  Resource paths are constrained to the project root after canonicalization;
  missing or unsupported assets keep the existing placeholder preview. The
  viewport remains an ImDrawList renderer and does not use the Engine renderer.
- Added `schemas/component-artifact.schema.json` and
  `.github/workflows/component-artifacts.yml`. Manual runs package the
  independent Toolchain bundle and Linux x86_64 Engine development package;
  version tags publish release assets with SHA256 and status manifests. The
  workflow has not yet run in GitHub Actions. Android/console packages and
  SDK Manager artifact download/install are not included yet.
- Extended the existing SDK Manager release check to show whether Toolchain
  and Engine releases contain an archive, manifest, and SHA256 asset. This
  checks GitHub metadata only and does not download or verify the files.
- `dev` was fast-forwarded to `main` at `6202e76` and pushed to `origin/dev`.
- A local `ninja` build of `proteus-gui` did not complete within the 120-second
  command limit on its first attempt. A later 300-second attempt reached
  `main.cpp` compilation but did not finish before timeout. Standalone
  `-fsyntax-only` checks passed for the changed SDLRenderer2 backend/viewport,
  the OpenGL backend branch, `manager/gui/main.cpp`, and
  `manager/core/host.cpp`. The optimized preset attempts timed out before
  completion. Fresh Debug builds then completed from `/tmp/proteus-gui-sdl-check`: the
  SDLRenderer2 configure/build passed, followed by an OpenGL3 reconfigure/build
  and final link. Ruby parsed the artifact workflow YAML, Python parsed the
  manifest schema JSON, and `git diff --check` passed. No CTest run or on-screen
  image inspection was made for this follow-up.

## Input device registry and Engine regression follow-up (2026-12-30)

- Added a fixed-capacity SDL-independent device registry to the stable input C
  ABI. A caller reports adapter-defined connection IDs, device class and
  capability bits, assigns a player index, and forwards removals. Duplicate IDs,
  absent IDs, invalid player indexes, and the 64-device limit return explicit
  results. `proteus_sdl2_update_device_registry()` applies SDL joystick and
  GameController add/remove events, is idempotent across duplicate add events,
  and reports button, axis, sensor, and rumble bits where SDL exposes queries.
  `proteus_sdl2_poll_event_with_registry()` applies registry updates while
  translating queued events. Native adapters still require caller updates;
  device names and persisted profiles are not included.
- Built the native Engine from `engine/` in
  `build/engine/input-device-registry` with Debug configuration and tests
  enabled, with glTF and optional native graphics disabled, installed the Engine
  package into that local prefix, and built and ran independent C consumers for
  both `Proteus::proteus-input` and `Proteus::proteus-sdl2`. The SDL consumer
  confirms the exported SDL target carries the new input registry dependency.
- `ctest --test-dir build/engine/input-device-registry --output-on-failure`
  passed 44 tests; `network_tcp_framing` was explicitly skipped by the
  sandbox-aware guard. The focused registry C ABI, virtual SDL controller
  hot-plug, and installed consumer tests passed.
- The first full run exposed two existing test issues: runtime JSON rejected a
  `ColorRect` root despite constructing and loading that node, and the SDL UI
  test passed `error.c_str()` in the same call that changed `error`, leaving a
  dangling diagnostic pointer on failure. The loader now accepts `ColorRect`
  roots. The UI test now stores each operation result before reading its error
  text and uses the current `assets/fonts` and `assets/audio` paths. The
  affected scene JSON and display UI tests pass in the final run.
- No physical controller, emulator, or hardware behavior was exercised in the
  host verification run. Console SDK compile/link evidence is recorded below.

## Cross-target input registry compile/link follow-up (2026-12-31)

- Using the existing SDK-selected Engine build directories, rebuilt the
  `proteus-sdl2` target for GameCube, Wii, Wii U, PS3, and Android arm64. Each
  target build recompiled and linked `proteus-input` including the new registry
  and linked `proteus-sdl2` including the hot-plug registry bridge.
- Wii/Wii U used devkitPro CMake toolchains and SDK SDL2; PS3 used PS3DEV
  PPU GCC and SDK SDL2; Android used NDK r30 and the Proteus SDL2 overlay.
  CMake emitted existing SDK package deprecation/static-library warnings on
  some console profiles. Builds completed despite those warnings.
- These results establish compile/link compatibility only. No generated
  console or Android executable was run, and no native device state, controller
  input, sensors, rumble, pixels, or audio output were validated.
- After adding `proteus_sdl2_poll_event_with_registry()`, rebuilt the same
  `proteus-sdl2` targets again on all five profiles. The updated virtual
  controller integration test exercises queued attach/detach events and passes
  on Linux; the cross builds remain compile/link evidence only.
- Built `proteus-controller-lab` in the native Debug Engine build with SDL2 and
  ran it with SDL's dummy video/audio drivers for a bounded 30 ms startup. It
  initialized, reported an empty device list, and exited normally. This checks
  startup and cleanup only; no physical controller or output path was present.
- Added portable action-profile encode/decode to `proteus-input`; the C ABI
  test verifies canonical round-trip values, caller-capacity reporting, and
  rejection of unsupported versions and malformed bindings. Profile file I/O
  is intentionally left to application filesystem adapters.
- Rebuilt the updated `proteus-input` archive, including the profile codec, with
  devkitPPC for GameCube, Wii, and Wii U; PSL1GHT PPU GCC for PS3; and Android
  NDK r30 arm64. The first PS3 compile exposed older libc++ namespace
  differences for C parsing/formatting routines; using their global C names
  fixed it. These are archive compile/link checks, not profile-file runtime
  validation on the targets.
- Built the cross-only C input-profile link probe on all five profiles. It
  references the public encoder from C and links against the target
  `proteus-input` archive; target execution remains unclaimed.
- Built and ran the SDL2-backed profile file test for valid round-trip,
  insufficient caller capacity, and malformed format rejection. Installed the
  Engine package and compiled an independent C consumer against
  `Proteus::proteus-input-profile-sdl2`, including its transitive filesystem
  and SDL2 link dependencies.
- Cross-built the SDL2 profile file adapter and linked its C-only probe on
  GameCube, Wii, Wii U, PS3, and Android arm64. These results validate selected
  SDK compile/link wiring only; no target filesystem or profile operation ran.
- The full native Engine CTest run after this addition registered 46 tests:
  45 passed and `network_tcp_framing` was skipped by its sandbox guard.

## Wii Proteus Companion first screen (2026-12-31)

- Added `projects/proteus-companion-wii` as a standalone Engine project with a
  red libogc console screen, Wii/build diagnostics, network information, and
  an explicit disconnected desktop session state.
- Configured with `cmake -S projects/proteus-companion-wii -B
  build/projects/proteus-companion-wii`, the Proteus Wii toolchain, and the
  installed Wii Engine package in `build/proteus-workspace`. The build linked
  a PowerPC Wii ELF and ran `elf2dol` to create
  `proteus-companion-wii.dol`. `cmake --install` placed the ELF and `bin/boot.dol`
  in a local staging prefix.
- Build/package only: no emulator or physical Wii was used. Red pixels, DHCP,
  the displayed system values, and HOME exit behavior remain unverified on a
  running target. The desktop-initiated connection/session viewer is not yet
  implemented.
