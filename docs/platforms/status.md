# Platform status

| Target | Current evidence |
| --- | --- |
| Linux | Reference host. Native Workbench and Engine builds, both Workbench renderers, independent Engine consumer, and dummy-driver sample execution. Prior sample run loaded PNG/WAV/TTF and rendered a textured 12-triangle OBJ mesh. The cgltf 1.15 importer and testbed integration compile/link; refreshed mascot splash compiles/links but has not been visually checked. `proteus-ui-sdl2` and the testbed menu compile/link; JSON scene loader passes CTest and the installed-package menu loaded `main.scene.json`, rendered five dummy-driver frames, and started WAV playback. Optional GL 3.3 `Proteus::proteus-gfx-opengl` built, installed, linked through an independent consumer, and passed Mesa offscreen pixel checks for colored 2D, textured 2D, and MVP 3D triangles. Optional Vulkan offscreen renderer built and installed; CTest verified clear and colored-triangle pixels on Mesa llvmpipe (LLVM 20.1.2), and an independent consumer linked the installed target. The versioned portable SDL2 graphics facade passes software-renderer pixel checks and an independent installed consumer link. No Vulkan window presentation, texture draw, depth, or runtime glTF load/render check has been performed. |
| Wii U | devkitPPC GCC 16.2.0 and SDL2 2.32.10. Current Engine and testbed compile/link; a fresh cross build also linked the SDL2 portlib check, SDL UI/image consumer, and GX2 geometry probe. The bounded JSON scene loader finds JsonCpp in shared `/opt/devkitpro/portlibs/ppc`, and the menu sample links as 32-bit big-endian PowerPC ELF. Native WUT VPAD input adapter and C ABI link probe compile/link, covering GamePad buttons, sticks, calibrated touch, motion, rumble, battery code, and headphone state; device behavior remains unverified. The portable graphics facade and installed independent consumer compile/link as PowerPC ELF. No target execution. WUT did not emit RPX, so no WUHB. GX2 clear adapter and experimental indexed clip-space and MVP colored/textured mesh paths compile/link. It owns GX2R mesh buffers and CPU-loaded RGBA8 textures with allocation-size queries; an opt-in viewport/scissor, full-Z clipping, depth, and alpha-blend setter is included. The independent installed consumer links. Native `Proteus::proteus-imgui-gx2` now compiles/links with the official ImGui SDL2 platform backend, and a separate consumer links against its installed Engine package. Font-atlas upload, indexed texture ranges, clip rectangles, and alpha blend code are present, but target pixels and VPAD input are unverified. Mesh, owned texture, and offscreen target destruction synchronously drains queued draws before releasing GPU-visible memory; deferred retirement remains open. The opt-in CafeGLSL shader packaging command and install path compile-tested with a fixture executable; authentic `.gsh` generation/loading, MVP uniform behavior, state behavior, and GX2 pixels remain unverified. Lua source archive and consumers compile/link. SDK SDL2_image/SDL2_net configs warn shared targets are converted to static. |
| Wii | devkitPPC GCC 16.2.0; installed SDK SDL2 2.28.5. Current Engine and testbed compile/link; bounded JSON scene loading finds JsonCpp in shared `/opt/devkitpro/portlibs/ppc`, and the menu sample links as 32-bit big-endian PowerPC ELF. Native libogc PAD and WPAD input adapters, including C ABI probes, compile/link; no device input or sensor behavior tested. The portable graphics facade and installed independent consumer compile/link as PowerPC ELF. GX fixed-function colored/textured 2D triangles and caller-matrix colored/textured 3D triangle adapters plus C/C++ link probes build as 32-bit big-endian PowerPC ELFs; the new `proteus-ui-gx` Panel background/border adapter compiles and links. Host CTest covers RGBA8 tiling and padded rows. No target execution or rendered output. No WAD. Lua source archive and consumers compile/link. An isolated upstream SDL2 2.32.10 OGC port build and independent `SDL_RenderGeometry` C consumer link also pass; this did not update the installed SDK. SDK SDL2_image config warns its shared target is converted to static. |
| PS3 | PS3Dev PPU GCC 7.2.0 and SDL2 2.0.13 headers in the currently inspected SDK profile. Engine, testbed, native `io/pad.h` input adapter plus C ABI probe compile/link as 64-bit big-endian PowerPC ELF. cellPad reports mapped buttons, normalized sticks, raw pressure/SIXAXIS values, device capabilities, mode controls, and capability-checked rumble; all controller behavior remains unverified. The portable graphics facade and installed independent consumer compile/link as 64-bit big-endian PowerPC ELF. The optional runtime scene JSON target builds pinned JsonCpp 1.9.6 with a local GCC 7.2 `snprintf` compatibility include; its installed consumer links. Experimental RSX indexed clip-space color and RGBA8-textured mesh adapter, four SDK-compiled Cg shader assets, texture upload path, and independent installed-package consumer compile/link. Resource destruction synchronously fences the owning context; cross-context use is rejected. No target rendering, execution, or PKG build. Proteus SDL2_image 2.8.4 now builds with stb PNG/JPEG support; the Engine image adapter and independent installed image consumer compile/link. Decode/render output remains unverified; WebP unavailable. The SDL2 portlib check, Proteus image consumer, and SDL UI/media consumer also compile/link as PPU ELFs; target-only pkg-config links MikMod/Vorbis mixer dependencies and relocates SDL2_mixer's stale CI prefix. The standard v0.0.19 workspace lacks SDL2_ttf, but the alternate Proteus-owned PS3 TTF overlay contains SDL2_ttf 2.24.0. Rebuilding the current Engine and sample against that overlay links TTF and FreeType symbols into the sample PPU ELF; rendered glyphs remain unverified. A pinned upstream PSL1GHT SDL2 2.0.13 baseline was patched for the current four-argument PS3DEV `rsxInit` API; its static archive builds and an independent SDL window/renderer C consumer links. An experimental upstream SDL2 2.0.18 + PSL1GHT patch compiles/installs in the workspace and implements a geometry queue through SDL's software triangle rasterizer for flat and textured calls; viewport state persists between flushed commands, and an independent clip-set/geometry/reset consumer links as a big-endian PPU ELF. A Proteus integration fix now propagates `pthread` for static PS3 SDL 2.32.10 consumers; its SDL portlib smoke executable links. PS3 geometry pixels and runtime remain unverified, and the SDK-installed SDL remains 2.0.13. ImGui's native RSX renderer and PS3 source/link probes are now available; installed-consumer and visual validation remain open. SDLRenderer2 ImGui is skipped for the installed SDL2 2.0.13 SDK package because it lacks `SDL_RenderGeometryRaw` (requires SDL 2.0.18+). The prebuilt SDK Lua 5.4.5 archive still fails linking due duplicate object definitions. SDK SDL2 config warns its shared target is converted to static. |
| GameCube | devkitPPC GCC 16.2.0. Native libogc PAD adapter and C ABI probe compile/link as a 32-bit big-endian PowerPC ELF. GX native clear adapter, fixed-function colored/textured 2D triangles (textured path uses source-alpha blending) and caller-matrix colored/textured 3D triangle adapters and linked consumer probes, SDL2 geometry bridge, and independent consumers compile/link as 32-bit big-endian PowerPC ELFs. Host CTest covers GX RGBA8 tiling and padded rows. Proteus-built Lua 5.4.9 archive and independent C++ consumer compile/link. An isolated upstream SDL2 2.32.10 OGC port build and independent `SDL_RenderGeometry` C consumer link also pass; the installed SDK has not been updated. Game runtime, controller behavior, GX rendered output, packaging, and hardware execution remain unverified. |
| Xbox (nxdk) | Proteus-dispatched C and C++ executable probes link with local NXDK wrappers using workspace-provided LLD 18.1.3 and a workspace C++ runtime overlay; no global SDK install changed. The complete default Engine target set builds against the experimental SDL2 2.32.10 NXDK port: SDL lifecycle, filesystem/threading, SDL geometry renderer, C ABI graphics facade, UI and raylib SDL bridge compile. `proteus_sdl2_portlib_test` exercises capability query, RGBA8 upload, colored/textured geometry, mesh lifecycle and present, opens an SDL audio device and queues PCM, then links as PE32. Linux dummy-driver execution passes these operations, but is not NXDK output evidence. The core hello sample also links as PE32; it is not a rendered SDL sample and no Xbox binary ran. NXDK's no-SAL define is propagated by the imported SDL target; the Engine graphics facade/renderer compile with exceptions disabled. An independent video/audio/joystick/geometry consumer also links as PE32 with NXDK USB. Image-file decoding, controller discovery/input/rumble, audible output, display pixels and packaging remain unverified. No SDL2_image, mixer, ttf or net dependency was available to the Engine build. See [NXDK integration](nxdk.md) and the [verification record](../verification.md). |
| Xbox One | No Proteus toolchain or build preset. The original Xbox nxdk profile does not target Xbox One. See [Xbox One feasibility](xbox-one.md); only a Windows-hosted Developer Mode/GDK workflow is a possible next investigation, and no Xbox One build or test has been performed. |
| Android | NDK r30 / Clang 21.0.0 configured arm64-v8a/API 24. SDL2 2.32.0, SDL2_image 2.8.4 (stb PNG/JPEG), SDL2_mixer 2.8.0 (WAV/minimp3), and SDL2_ttf 2.24.0 (bundled FreeType) were built static for the normal Engine profile. In a separate APK profile, shared SDL2 plus static media archives built; Engine and the Simple Sample `libmain.so` linked as AArch64 ELF with `DT_NEEDED` on `libSDL2.so`, including a fresh exact-package consumer check. The optional Engine ImGui wrapper and installed SDL renderer consumer also link as AArch64 `libmain.so`. Independent C-only threading, image, mixer, and TTF consumers also link. APK packaging is still unverified: the local SDK has API 33 but not API 35, Gradle is absent, and no APK was produced. The cached SDL Android project does include `SDLActivity.java`; this source presence is not packaging evidence. Device execution, media decode/playback, glyph output, and sensor delivery remain open. |
| PSP | `PSPDEV=/home/topher/bin/pspdev` and the SDK's `pspdev.cmake` are detected. CMake selects `psp-gcc`, but the host compiler executable requires x86-64-v3 while this AMD E-300 host lacks those ISA features; compiler identification and the initial C try-compile fail before Engine configure. No PSP Engine build is claimed. The SDK compiler must be rebuilt for this host baseline or run on a compatible host. |
| Vita | The current process has `VITASDK=/opt/vitasdk`, but that directory and its `vita.toolchain.cmake`/`arm-vita-eabi-gcc` are absent, so a fresh Proteus configure fails at toolchain discovery. Earlier Vita compile/link results recorded below were made against a previous local SDK state; they do not verify the currently configured path. No current Vita Engine build is claimed until the active VITASDK root is restored or corrected. |
| Xbox 360 | Proteus has separate LibXenon and XSDK profiles. A local LibXenon source checkout exists at commit `6be28d9`, but no Xenon compiler was found and the managed prefix contains metadata only; no LibXenon compile/link is verified. Its upstream bootstrap was not run because it downloads without hashes, may use sudo, deletes a build directory, and assumes `/opt/local`. XSDK is not installed; synthetic CTest fixtures cover separate-root and bundled layouts, and its pinned source recipe has not been executed. The Engine hello XEX integration is unbuilt against real SDK files. `Wolf3s/SDL2x360` headers identify SDL 2.32.10, but its repo has no root license and its RXDK-360 migration remains TODO. A separate MIT RXDK-360 `xbox-360-port-enablers` project reports D3D9, audio, input, and network hardware tests; Proteus has not run it, and its filesystem/shader limitations are noted. OXDK is a Linux/macOS user-XDK route; RXDK-360 currently targets Windows/Visual Studio. No Xbox 360 SDL2 build or Proteus runtime test is established. See [Xbox 360 development paths](xbox360.md). |
| Switch | Experimental devkitPro wrapper. A fresh Engine build and install passed with cached pinned JsonCpp/cgltf sources, and the Simple Sample linked against that exact package. This is compile/link evidence only; no Switch runtime, packaging, or hardware test was performed. |
| 3DS | Experimental devkitPro wrapper. Engine core and scene JSON targets compile/link, but the installed package has no SDL2 support target. The SDL2-based Simple Sample therefore stops at configure with `ProteusEngine was installed without the SDL2 support target`; no 3DS application is currently buildable through this sample path. |
| PS2, PS4, Dreamcast, Windows | Experimental wrappers. Target compilation and linking were not attempted in this audit because no matching SDK/toolchain was resolved. |

## Current NodeUI layout-container evidence (2026-12-22)

- The current `HBoxContainer`/`VBoxContainer` scene and UI changes compiled for
  GameCube/Wii GX, Wii U GX2, and PS3 RSX; the scene JSON target also compiled
  for each. Linux Engine CTest passed 41/41, and the complete Workbench CTest
  suite, including nested Engine configure/build/test, passed 34/34.
- Android NDK r30 compiled and linked `proteus-scene-json`. This does not
  establish an Android UI renderer or APK.
- Fresh NXDK configure resolves the installed toolchain and Clang 18.1.3 but
  fails CMake's compiler link probe because `nxdk-link` cannot find host `lld`.
  No Xbox engine target was produced. `lld` and `ld.lld` were not found in the
  local PATH or NXDK tree during this check.
- The current shell exposes `VITASDK=/opt/vitasdk`, but the directory is
  absent. `PSPDEV` is unset. Vita and PSP were not built in this check.
- No console or Android target was executed. Console visual behavior remains
  unverified.

The reusable SDL2 consumer now runs the stable C graphics facade's
capability query, embedded BMP decode, RGBA8 texture create/update, colored and
textured indexed geometry, mesh lifecycle, present, and queued PCM checks.
Linux dummy-driver execution passes 10/10. The same consumer compiles and
links against NXDK SDL2 2.32.10, a workspace PS3 SDL2 2.32.10 port, Wii U SDL2
2.32.10, and VitaSDK SDL2 2.26.3. These target binaries have not run; they
prove compile/link coverage only. PNG/JPEG decoding through SDL2_image is not
covered by this consumer.

A fresh incremental build of the RSX-enabled PS3 Engine profile recompiled
`proteus-gfx-rsx` and `proteus-ui-rsx` and linked the geometry and UI probes as
static big-endian PPU ELFs. It used the SDK portlib prefix, whose profile still
lacks JsonCpp, SDL2_ttf, and raylib. This remains compile/link evidence; no PS3
binary or rendered output was tested. See the [verification record](../verification.md#ps3-rsx-enabled-engine-rebuild-2026-12-20).

The PS3 `Proteus::proteus-ui-rsx` scene adapter compiles and links with the
PS3DEV toolchain, and a separate project links it through the installed Engine
package. It submits Button fills and TextureRect meshes through the existing
RSX shader pipeline. At the time of that earlier probe, text controls were
unavailable because the SDK profile had no SDL2_ttf. A newer Proteus-owned
workspace port now links through the SDL UI adapter; output remains unverified.
The PS3 SDK's SDL2 is still version 2.0.13 and has no SDK-installed SDL2_ttf.
For the new workspace probe, SDL2 2.32.10 and SDL2_ttf 2.24.0 were selected
explicitly with `SDL2_DIR`/`SDL2_ttf_DIR`; the Engine TTF adapter, RSX LineEdit
link probe, and SDL geometry portlib consumer linked as static big-endian PPU
ELFs. No target binary was run, and glyph or RSX pixels are unverified.
The current GX2 and RSX adapters also consume inherited `Theme` focus, button,
tab, and text colors. Panel background and border geometry now uses authored
Panel colors or inherited theme colors. Fresh Wii U GX2 and PS3 RSX builds
compile/link this change; no target image has yet verified its appearance.

## Optional OpenSceneGraph evaluation

The upstream 3.6.5 checkout is pinned at
`a827840baf0786d72e11ac16d5338a4ee25779db`. Linux static `osg` and
OpenThreads archives built, and an independent GL-linked Group/Geode consumer
ran. Android arm64 with NDK r30/Clang 21 and GLES2 built both archives and
linked an independent AArch64 consumer; no device/emulator run was made.
The full Engine preset matrix was attempted with a cross-safe OpenThreads mutex
fallback. GameCube/Wii/Switch compile OSG source objects but stop in upstream
`GLExtensions.cpp` because `dlfcn.h` is missing. Wii U/PS3/3DS fail CMake
generation on missing desktop OpenGL headers, Vita lacks `OPENGL_gl_LIBRARY`,
and original Xbox cannot link its compiler check because `lld` is unavailable.
PS4/PSP/Xbox 360/PS2/Dreamcast/Windows stop at missing SDK/toolchain discovery.
Only Linux and Android produced complete OSG archives; there is no console OSG
archive, consumer link, or Proteus GX/GX2/RSX renderer. See
`tests/osg-probes/README.md` and `docs/verification.md` for exact evidence.

## Optional physics Engine adapters

| Target | Current evidence |
| --- | --- |
| Linux | Box2D 2.4.1 and Bullet 2.88 simulation and C ABI tests pass. Both world APIs support live collider resizing. `PhysicsScene2D`/`PhysicsScene3D` map scene components, serialize physics properties, and synchronize transforms; 2D/3D scale-driven resizing and scene hinges are tested. |
| Android arm64 | Box2D 2.4.1 and Bullet 2.88 source/Engine adapters build; their C consumers link as AArch64 PIEs using NDK r30. Latest Box2D and Bullet C consumers cover live resize; both physics scene adapters compile. APK packaging/device execution remain unverified. |
| GameCube / Wii | Box2D 2.4.1 and Bullet 2.88 source/Engine adapters build; C consumers link as static big-endian ELF32 PowerPC. Latest Box2D and Bullet C consumers cover live resize; both scene adapters compile, and Wii also builds scene JSON. No hardware execution. |
| Wii U | Box2D and Bullet source builds plus Engine C consumer links pass as big-endian PPC executables. Both C consumers cover live resize; 2D/3D scene adapters compile, and Wii U also builds the 3D scene JSON loader. No target execution. |
| PS3 | Box2D and Bullet source builds plus Engine C consumer links pass as big-endian PPU executables. Bullet's missing `memory.h` is supplied by the tracked, target-scoped `engine/compat/ps3/memory.h`. Both C consumers cover live resize; 2D/3D scene adapters compile. No target execution. |
| Other profiles | Prior standalone probes cover installed devkitPro Box2D/ODE PowerPC archives and Switch Bullet. The optional Proteus Bullet adapter has not been built for other targets. |

The optional Bullet adapter exposes boxes, spheres, Y-axis capsules, live
shape resizing, hinge constraints, pose/velocity/material/filter controls,
contact snapshots, raycasts, and stepping. The scene bridge connects 3D body
and hinge components to those APIs, loads their properties from scene JSON,
tracks Node3D scale edits, and synchronizes body poses. Box2D's C++/C API
supports live box-fixture resizing, and the scene bridge applies Node2D scale
edits after registration. Console build/link evidence does not establish
runtime behavior, performance, or memory usage on hardware.

## Engine preset and renderer probe update (2026-12-18)

- Engine presets are in `engine/CMakePresets.json`, separate from root Manager
  presets. They dispatch through `cmake/toolchains/Proteus.cmake`, use explicit
  target IDs, separate output directories, and a build-local Proteus workspace.
- Wii U configure resolved `/opt/devkitpro/cmake/WiiU.cmake`, selected
  devkitPPC GCC/G++ 16.2.0, found the WUT VPAD adapter and devkitPro portlibs,
  and generated the GX2 renderer build. The complete Engine default target set
  built with glTF/tests/examples explicitly disabled, including SDL2 image,
  mixer, TTF and net wrapper libraries. `proteus_gx2_geometry_link_probe.elf`
  linked. Hardware pixels are not verified.
- PS3 configure selected `/home/topher/bin/ps3dev/ppu/bin/powerpc64-ps3-elf-gcc`
  and `...-g++` (GCC 7.2.0). The RSX renderer build compiled Cg shader assets,
  compiled `rsx_renderer.cpp`, archived `proteus-gfx-rsx`, and linked
  `proteus_rsx_geometry_link_probe`.
- The first PS3 configure failure was the SDL2 SDK config's embedded CI include
  path (`/home/runner/work/ps3dev/...`), not the PPU compiler. Proteus's SDL2
  module now relocates imported SDL2 target include and library paths against
  the selected SDK portlib prefix while retaining transitive link metadata. The
  PS3 configure then generated successfully. SDK SDL2_image/ttf/net packages
  were not found, and SDL2_mixer fell back to raw-library lookup with a warning;
  those media features therefore are not validated by this probe.
- Android arm64 configured through `ANDROID_NDK_ROOT` and built the native
  Engine, action-map, Android sensor and scene libraries with NDK r30 / Clang
  21.0.0. SDL2 and the format/media ports are absent from the selected Android
  roots, so this did not build an SDL-backed app or APK.
- Linux preset parsing and configure succeed with glTF enabled without a
  network request. Building `proteus-gltf` triggers the pinned cgltf 1.15
  source download as a build target; that download failed because DNS for
  `github.com` is unavailable here. `PROTEUS_CGLTF_SOURCE_DIR` bypasses this
  fetch for an existing reviewed checkout.
- The PS3 SDL headers in this SDK report version 2.0.13 and do not define
  `SDL_Vertex`/`SDL_RenderGeometry`. The SDL geometry conversion helper is now
  inside the same 2.0.18 compile guard as the API calls. The PS3 SDL2 renderer
  library then compiles; older SDL2 reports indexed geometry unsupported at
  runtime through the existing compatibility branch.
- No GX2 or RSX binaries were run. The existing `docs/verification.md` entries
  continue to record earlier broader platform consumer evidence; this update
  only adds the commands and evidence above.

The Wii U GX2 adapter now exposes separate WHBGfx TV and GamePad display
passes with surface-size queries, color/depth binding and clearing, scan-buffer
copy, and frame completion. These calls compiled and linked in the fresh Wii U
GX2 probe using devkitPPC GCC/G++ 16.2.0. They require the application to own
WHBGfx initialization and ProcUI foreground handling; scene viewport routing,
DRC input/audio, and actual scanout remain unverified.

`WiiUGamePadViewport` now loads as a runtime scene node. SceneTree can dispatch
input by primary/GamePad display, and the SDL UI renderer previews each subtree
separately. Host pixel/input/JSON tests pass; the scene JSON and SDL UI libraries
also compile for Wii U. `WiiUSceneInputRouter` converts VPAD samples into
SceneTree button/touch events and compiles for Wii U, Wii, and PS3; synthetic
host routing tests pass. The native `proteus-ui-gx2` scene renderer and a Wii U
GX2 UI link probe now compile/link for Button fills/captions, Labels,
TextureRects, and separate TV/GamePad subtree passes. Device output, hardware
VPAD event delivery, and GamePad audio remain unverified.

Homebrew export artifacts are verified for Wii, Wii U, and PS3. Wii WAD and Wii U WUP installers, plus emulator/physical hardware installation and execution, remain unverified. SDK detection and library inventory are reported separately from compiler and linker results. See the [verification record](../verification.md) for details.

The SDL2 input bridge exposes mapping insertion/file loading, mapped controller
handles, sensor capability/enable calls, timestamped motion events, and basic
rumble capability/output. Linux virtual-joystick mapping/lifecycle and
unsupported sensor/rumble reporting plus synthetic accelerometer translation
pass. The bridge compiles against Wii, Wii U, and PS3 SDL2 ports; console sensor
delivery, mappings, haptics, and physical controller behavior remain
unverified.

The SDL-independent `Proteus::proteus-input` action-map library and its
`proteus-scene` dependency compile for Wii, Wii U, and PS3. Linux C/C++ tests
cover the action-map ABI and remapped SceneTree input; profiles are not yet
persisted or managed in the Editor.

Cross-target package lookup checks existing SDK/community portlib prefixes
before appending the Proteus-managed `platforms/<target>` prefix. The dispatcher
records detected prefixes in `PROTEUS_SDK_PORTLIB_ROOTS`; see
[`dependencies.md`](../dependencies.md) for supported path conventions and
overrides. Finding a prefix does not imply that a library is present or usable.
Lua's prebuilt package is only present in the local PS3 SDK prefix. The pinned
Proteus Lua source has now compiled and its C++ consumer linked on GameCube,
Wii, Wii U, and PS3. Xbox nxdk compiles the Lua archive and consumer object but
cannot link without `lld`. No target executable was run.
# Network transport evidence (2026-12-19)

Proteus exposes a bounded TCP client/listener C API with a versioned frame
format. The host loopback test passes; Wii U's SDL2_net backend and PS3's
PSL1GHT `libnet` backend both compile and link. PS3 accepts numeric IPv4 only.
No target network code has run on hardware, and no Wii U-to-PS3 exchange has
been verified. Wii and GameCube SDKs inspected here lack SDL2_net.

## v0.0.10 build snapshot (2026-12-21)

- Linux Engine CTest: 37/38 passed under the sandbox; the loopback TCP test
  passed in a separate run with local socket access. The Proteus GUI target
  compiled and linked; it was not launched in this check.
- GameCube, Wii, and Wii U Engine plus Simple Sample compile/link probes passed
  with the v0.0.10 scene and media integration. Outputs are big-endian
  PowerPC ELF32 and were not run.
- PS3 Engine and Simple Sample compiled/linked against PS3DEV PPU GCC 7.2.0,
  Proteus SDL2 2.32.10, SDL2_ttf, cgltf, and the RSX backend. The sample uses
  static PPU ELF output; scene JSON, video, and networking are disabled in
  this profile. No PS3 target run was performed.
- Android NDK r30 compiled/linked the Engine and sample as AArch64 `libmain.so`.
  APK packaging and device execution remain unavailable in this environment.
- NXDK reaches sample link but its `nxdk-link` wrapper cannot find `lld`.
  PSPDEV is not present in the current environment and the configured VitaSDK
  root is absent. These targets remain unverified.

## v0.0.11 scene JSON follow-up (2026-12-21)

- Scene JSON is enabled by default, using the selected SDK's JsonCpp package or
  a pinned JsonCpp 1.9.6 build under Engine `_deps`; an offline source override
  remains available.
- Linux Engine CTest passed 38/38. The Linux sample loaded its staged scene
  JSON with SDL dummy drivers. GameCube, Wii, and Wii U sample links were
  refreshed against the devkitPro JsonCpp package, each with scene JSON enabled.
  Android and PS3 Engine/sample builds also enabled the scene JSON target and
  linked (`libmain.so` and static PPU ELF respectively). No target was executed.
- The 30-test Workbench suite passed after rebuilding CLI/core and the GUI.

Current installed-SDK recheck for v0.0.11:

- The PSPDEV SDK is present at `/home/topher/bin/pspdev` and Proteus resolves
  its SDK CMake toolchain and compiler. CMake's compiler probe fails before
  compilation because the bundled `psp-gcc` binary reports `CPU ISA level is
  lower than required` on this host. No PSP Engine or sample build is claimed.
- `VITASDK=/opt/vitasdk` is set, but that directory is absent, so a fresh Vita
  toolchain configure is unavailable. NXDK's sample build still fails in
  `nxdk-link` because its host `lld` dependency is not found.
- These SDK/toolchain blockers do not affect the successful Linux,
  GameCube/Wii/Wii U, Android, and PS3 builds listed above. Android is a shared
  native library rather than an APK, and console artifacts were not executed.

## v0.0.12 LineEdit keyboard traversal (2026-12-21)

- Linux Engine rebuilt and all 38 CTests passed. The focused scene input and
  SDL display/UI tests also passed 2/2 after adding synthetic Tab and
  Shift+Tab events. The Linux Simple Sample was reinstalled/relinked against
  Engine 0.0.12 and its menu smoke run loaded scene JSON, image, font, and WAV.
- Android NDK r30 rebuilt the Engine, installed the Engine 0.0.12 package into
  the Proteus workspace overlay, and relinked the sample as AArch64
  `libmain.so`. No APK or device run is claimed.
- Scene/UI targets rebuilt for GameCube, Wii, and Wii U, including Wii U GX2;
  the PS3 SceneTree, SDL UI, and RSX UI targets also compiled/linked with PPU
  GCC 7.2.0. These are compile/link checks only; target keyboard behavior and
  UI rendering were not run on hardware.

## v0.0.13 Unified NodeUI focus (2026-12-21)

- The Linux Engine rebuilt with unified Button/LineEdit focus and mixed-control
  traversal tests. All 38 Engine CTests passed after rerunning the TCP loopback
  test with local bind permission. The clean build disabled optional cgltf
  fetching because network access is restricted in this environment.
- GameCube, Wii, Wii U, PS3, and Android compile/link checks were performed
  before this focus-only test extension on the same SceneTree implementation;
  no target was executed. This version has no new hardware evidence.
- The Engine `linux` preset in the existing build cache is blocked by a stale
  Box2D source override. A fresh Linux build directory was used for validation.

## v0.0.14 Engine preset configuration (2026-12-21)

- The Engine base preset now disables optional Box2D and Bullet adapters unless
  explicitly enabled in a user profile. Reconfiguring the existing Linux
  preset succeeded with its stale Box2D source path still present in cache.
  This verifies CMake configuration only; the preset's build and optional
  physics variants are not newly verified.

## v0.0.15 LineEdit editing (2026-12-21)

- Linux Engine UI tests cover UTF-8 code-point movement, selection and
  replacement, Home/End, Backspace, forward Delete, and SDL key routing. The
  full suite passed 38/38 across the restricted run plus the isolated
  loopback test with socket permission.
- SceneTree and SDL UI libraries compiled/linked with Android NDK r30,
  GameCube, Wii, Wii U (including GX2 UI), and PS3 (including RSX UI). These
  are target compile/link checks only, with no device or console execution.
- Original Xbox/NXDK configure still fails in the compiler link probe because
  `nxdk-link` invokes a host `lld` executable that is not installed or on PATH.

## v0.0.16 typed signals and NodePath lookup (2026-12-21)

- Linux tests validate multiple typed signal callbacks, disconnect during
  emission, relative and absolute scene paths, and missing-path handling.
- SceneTree/SDL UI targets compile/link with Android NDK r30, GameCube, Wii,
  Wii U/GX2, and PS3/RSX. No target execution is claimed.

## v0.0.17 serialized NodeUI connections (2026-12-21)

- Scene JSON validates and stores Button `pressed` and LineEdit
  `text_changed`/`text_submitted` connections with source paths, target paths,
  and named methods. SceneTree dispatches them after C++ explicitly binds the
  method. The Simple Sample uses this path for Start, Exit, and name submit.
- Linux Engine CTest passed 37/38 in the sandbox; the loopback networking test
  passed when rerun with local socket permission (38/38 total). The updated
  Linux sample rebuilt against the freshly installed Engine and its dummy SDL
  menu smoke run loaded JSON and started WAV audio. Android arm64, PS3/RSX,
  and Wii U/GX2 scene JSON targets compiled/linked; earlier v0.0.16 evidence
  covers GameCube and Wii UI libraries. No target runtime or APK is claimed.
- The host `project_manifest` round-trip test passes. Editor connection
  authoring, script method registration, and Android APK packaging remain open.

## v0.0.18 Editor signal connection authoring (2026-12-21)

- The Node Inspector can author Button and LineEdit signal connections, choose
  target nodes, edit valid C++ method identifiers, and remove connections.
  Scene model operations update connection paths when a subtree is moved or
  renamed, and delete links to removed nodes.
- GUI target built and linked; `project_manifest` passed. Full Workbench CTest
  passed 29/30, with the nested Engine suite at 39/40. The sole failure is
  loopback socket creation inside the restricted sandbox. The automatic review
  did not finish on the requested elevated rerun. No additional platform SDK
  or device runtime was tested for this Editor-only change.

## v0.0.19 CheckBox NodeUI (2026-12-21)

- Added `CheckBox` with checked-state scene serialization, inherited Button focus/input, a boolean `toggled` signal, and runtime C++ method dispatch. The Editor Inspector can edit its label and initial state and author `pressed`/`toggled` connections.
- Linux Engine tests pass for pointer and controller toggles, no-op state writes, JSON loading, and boolean signal dispatch. The Proteus GUI target built and linked. The Linux Simple Sample now contains a Music enabled checkbox; its dummy-driver menu smoke run loaded the scene and started WAV playback.
- Android arm64 NDK r30 compiled/linked Engine, SDL2 UI, scene JSON, and the Simple Sample as `libmain.so` against the shared-SDL APK workspace. Wii U compiled/linked Engine, GX2 UI, scene JSON, and the Simple Sample ELF. PS3 compiled/linked Engine, RSX UI, scene JSON, and the Simple Sample PPU ELF.
- These are compile/link results only for non-Linux targets; no Android APK, emulator, or console runtime was tested. CheckBox appearance and text remain to be visually validated on each backend.
- PSP configure was attempted with `PSPDEV=/home/topher/bin/pspdev`; its `psp-gcc` compiler probe exits with `CPU ISA level is lower than required`. Vita configure was attempted with `VITASDK=/opt/vitasdk`; the configured directory is absent, so the wrapper finds no toolchain.
- Original Xbox configure reaches the local NXDK compiler wrapper, but `nxdk-link` exits because host `lld` is not installed. No SDK files were modified. Android APK packaging remains blocked because Gradle is not installed; the sample's shared-SDL `libmain.so` compile/link did pass.

## v0.0.20 platform rebuild and sample consumer verification (2026-12-21)

- Fresh Engine configure/build passed for Linux, Android arm64, GameCube, Wii, Wii U, PS3, Switch, and 3DS. Cached pinned JsonCpp 1.9.6 and cgltf 1.15 sources were supplied where network FetchContent was unavailable.
- The Simple Sample compiled and linked against the exact freshly staged Engine package for Linux, Android arm64, GameCube, Wii, Wii U, PS3, and Switch. Android output is an AArch64 `libmain.so`, not an APK. The Linux sample also passed a four-frame dummy SDL video/audio `--menu` smoke run, loading scene JSON and the icon PNG and starting the WAV path.
- 3DS Engine compile/link passed, but the Simple Sample cannot configure because the 3DS package exports no SDL2 support target. PSP configure is blocked before Engine configuration because its installed `psp-gcc` requires x86-64-v3, unsupported by this host. Vita is unresolved: the active `VITASDK=/opt/vitasdk` directory and toolchain are absent. NXDK compiler identification passes, but its link probe fails because `/home/topher/bin/nxdk/bin/nxdk-link` cannot find `lld`.
- Native Engine CTest passed 41/41 with only `network_tcp_framing` excluded because this sandbox cannot create a loopback socket. Workbench CTest passed 29/29 with its nested Engine CTest launcher excluded; the nested Engine configure and build tests passed independently. No target hardware/emulator execution is claimed.
- Android APK packaging remains blocked by absent Gradle and Android SDK platform 35. No tool or SDK installation was performed during this verification.

## v0.0.21 refreshed SDK environment and Project Library (2026-12-21)

- Sourced `~/.bashrc` and confirmed the current SDK environment: `DEVKITPRO=/opt/devkitpro`, `DEVKITPPC=/opt/devkitpro/devkitPPC`, `PS3DEV=/home/topher/bin/ps3dev`, `NXDK=/home/topher/bin/nxdk`, `ANDROID_NDK_ROOT=/home/topher/bin/android-ndk-r30`, and `ANDROID_SDK_ROOT=/home/topher/bin/android-sdk`.
- CLI SDK discovery resolves Wii U to `/opt/devkitpro/cmake/WiiU.cmake`, PS3 to `/home/topher/bin/ps3dev/ps3.toolchain.cmake`, and Android to `/home/topher/bin/android-ndk-r30/build/cmake/android.toolchain.cmake`. The PS3 compiler wrappers are present under `$PS3DEV/ppu/bin`.
- `PSPDEV` remains unset in the sourced shell; `VITASDK` is set to `/opt/vitasdk`, but that directory is absent. These SDKs are not newly detected or buildable based on the refreshed environment.
- The reusable `Proteus::project-library` service and its `project_manifest` CTest passed. The final Workbench GUI target then rebuilt and linked successfully, including the extracted tab-aware `scene_preview.cpp`; the `project_manifest` CTest passed again (1/1).
- Local `gh api user` could not reach `api.github.com` from the sandbox. GitHub connector access was available, but no repository ref or file was mutated in this checkpoint.

## v0.0.23 NodeUI backend spacing and GX Panel slice (2026-12-21)

- GameCube and Wii now build and link the optional `proteus-ui-gx` module and
  an independent Panel consumer against their real devkitPPC SDK profiles.
  It renders Panel fill and border using the GX 2D geometry adapter; other
  Control types remain unrendered by this initial GX module.
- Wii U `proteus-ui-gx2` and PS3 `proteus-ui-rsx` rebuild with themed button
  label inset sizing and clipping. Linux `scene_display_ui_routing` passes.
- No GX/GX2/RSX console pixels, emulator run, or hardware run was performed.
  The Project Manager feature table, terrain/environment rendering, and
  Proteus Debugger are described in the new roadmap and remain unimplemented.

## v0.0.24 current-source SDK rebuild sweep (2026-12-22)

- Android arm64, GameCube, Wii, Wii U, PS3, 3DS, and Switch Engine build trees
  were regenerated against the current source and completed compile/link.
- The NXDK profile completed the Engine core and SDL2 UI archives. It still
  lacks image, mixer, font, networking, and video support in the selected
  profile, and no Xbox sample or runtime was tested.
- Vita's configured compiler paths point to an absent SDK root. PSP and Vita
  compilers were not present after sourcing the current shell configuration.
- These results are compile/link evidence only. There was no emulator or
  hardware execution, Android APK build, or console package validation.
- A fresh Simple Sample install-consumer was configured and linked against the
  refreshed Linux, Wii U, and PS3 Engine packages. Linux passed a four-frame
  SDL dummy-driver menu run with icon loading and WAV startup; Wii U and PS3
  executables were not run.
- The host Project Manager preset rebuilt and its complete 34-test CTest suite
  passed. This caught and fixed an omitted Linux profile in its nested Engine
  test, which had selected SDL_net and failed to bind loopback; the nested test
  now selects POSIX sockets and passes.

## v0.0.25 GX NodeUI control expansion (2026-12-22)

- The GameCube/Wii `proteus-ui-gx` adapter now draws themed Buttons and focus
  outlines, CheckBoxes, Labels, TextureRects, TabContainer headers, and
  ScrollBox clipping/scrollbars. Image loading and font rasterization remain
  optional and are enabled from the linked Engine image/TTF targets.
- Current GameCube and Wii SDK builds passed for the renderer and link probe.
  Both packages were installed to temporary prefixes; independent C++ consumer
  projects found `Proteus::proteus-ui-gx` and linked successfully.
- These are compile/link results only. No GX framebuffer was rendered or
  inspected on emulator or hardware.

## v0.0.27 ItemList NodeUI vertical slice (2026-12-22)

- The shared scene model and JSON loader now support ItemList rows, row height,
  selected index, pointer selection, focused keyboard/controller navigation,
  and `item_selected` connections. Linux scene JSON, input, and display tests passed 4/4;
  the SDL2 UI library compiled.
- ItemList rows now render through SDL2, GX, GX2, and RSX with selection and
  focus colors, text caching, and clipping. GameCube/Wii GX, Wii U GX2, and PS3
  RSX renderer targets compile and link; Linux software-render selection pixels
  pass. No console visual or runtime result is claimed. Inspector authoring is
  still open, and GX/GX2/RSX reject more than 116 visible rows per control.

## v0.0.28 ItemList Workbench authoring (2026-12-22)

- The Workbench Inspector can now create ItemList child nodes and edit rows,
  selected row, row height, layout, theme, enabled state, and selection signal.
  The scene preview draws authored rows. Manager feature detection recognizes
  the UI/input and font requirements.
- Project manifest tests passed 1/1 and the ImGui Workbench binary rebuilt.
  No manual GUI interaction or target-side Inspector was tested. The full
  Workbench CTest run passed 33/34 initially because its nested Engine network
  test could not bind loopback in the restricted sandbox. The loopback test and
  nested Engine suite both passed when rerun with local bind permission.

## v0.0.26 Wii companion transport and Project Manager test check (2026-12-22)

- Added a Wii TCP adapter on libogc/lwIP for host-name/IP resolution, client
  connections, nonblocking listener accept, framed sends, and framed receives.
  CMake selects it for Wii when the SDK's `network.h` and `libogc` are present.
- Wii's `proteus-net` archive and `proteus_net_link_probe.elf` compiled and
  linked; the existing debug-protocol archive and its
  `proteus_debug_protocol_link_probe.elf` also exist as statically linked
  target artifacts. Neither ELF was executed; no Wii network session or
  physical device was tested. Wii U uses its existing SDL2_net adapter and PS3
  uses PSL1GHT libnet. Protocol v2 now uses a Linux host-generated HMAC
  challenge, authenticates the server's accepted WELCOME, and HMAC-protects
  telemetry. No desktop GUI or console app exists; telemetry is not encrypted,
  and timeouts/rate limits remain open.
- The Project Manager rebuilt with no work required. A CTest run passed the
  first 25 of 36 tests before the runner session ended without a final summary.
  Its three UI-focused tests passed: project startup, Editor handoff, and
  scene-tree/Inspector save. This supports Linux preview testing, not a claim
  that every workflow is complete or that Android/consoles are supported.
- SDL GameController remains the portable game-facing controller API. The
  native SDL2 dependency recipe now explicitly requests `SDL_JOYSTICK=ON`;
  SDL 2.32.10 compiles its Windows XInput joystick driver when the Windows
  joystick backend and XInput headers are available. The Proteus Windows build
  has not been run. A parallel raw XInput API is not justified unless SDL is
  shown to omit a needed capability.

## v0.0.27 Debug protocol v2 and authenticated telemetry (2026-12-22)

- Protocol v2 removes the pairing secret from HELLO. The Linux host supplies a
  fresh OS-random nonce; the client proves possession of the pairing secret
  with HMAC-SHA256. The accepted WELCOME is authenticated, and subsequent log
  and performance frames use an HMAC bound to the message type and sequence.
- The RFC 4231 HMAC vector and bounded schema tests passed. The loopback test
  passed outside the sandbox, exercising the mutual challenge exchange,
  authenticated log/performance frames, and wrong-secret refusal.
- Wii and Wii U probes linked statically as 32-bit big-endian PowerPC ELFs;
  PS3 linked as a 64-bit big-endian PPU ELF. No target was executed. The debug
  server's OS-random challenge is implemented for Linux, Windows, and selected
  BSD-family hosts; only Linux was built/tested here. Target traffic remains
  unencrypted, and rate limits, timeouts, redaction, and UI integration remain
  open.

## v0.0.28 Desktop debug protocol simulator (2026-12-22)

- Added the installable Linux `proteus-debug-simulator` CLI. It performs the
  v2 authenticated handshake and sends synthetic log/performance telemetry.
- Built and installed the server/simulator into a disposable prefix, then ran
  the installed processes against each other on loopback. The host printed the
  expected simulator identity and telemetry and observed a client disconnect;
  both processes completed with exit status 0.
- This makes protocol development reproducible on the host. It is not a GUI
  viewer and does not implement the Wii/Wii U companion applications.
