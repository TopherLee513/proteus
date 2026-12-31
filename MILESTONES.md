# Proteus — implementation milestone checklist

All items start unchecked. Record commit, commands, logs, SDK versions and test evidence per milestone. Missing hardware or SDK means blocked/unverified, not passed. Complete M0 then M1 before building the GUI. Linux is the reference host; Wii U and PS3 are priority console targets. Godot 4.3 work is strictly post-alpha.

## M0 — Initialize repository and CMake foundation
- [ ] Initialize Git, README, MIT license (confirm owner approval), AGENTS.md and this checklist.
- [ ] Create cmake/toolchains, cmake/platforms, cmake/modules, cmake/package, include, src, backends, host, recipes, schemas, examples, tests and docs.
- [ ] Establish root CMakeLists.txt, version, C++17 runtime baseline, independently selectable host/runtime/CLI/GUI/tests/examples.
- [x] Create CMakePresets.json with separate native Manager Release (`host-cli`) and Debug (`host-cli-debug`) build directories; Engine target presets remain isolated in `engine/CMakePresets.json`, and `.gitignore` excludes machine-specific `CMakeUserPresets.json`. Both Manager profiles configure without SDK variables, and the Debug preset builds the Manager and tests.
- [ ] Create minimal real core library, exported Proteus::core target and standalone consumer test.
- [ ] Add install/export, relocatable package config, CTest, native CI and configurable parallel jobs.
- [x] Verify the native Manager (CLI/core/tests) and standalone native Engine without console SDK environment variables. Manager build passed; full CTest passed 20/20, including the nested Engine build and 39/39 Engine tests. The Engine TCP test requires loopback permission: it failed in the restricted sandbox and passed when rerun with the reviewed elevated test command. See `docs/verification.md`.

## M1 — Unified toolchain and platform sysroots
- [x] Define `proteus-toolchain/platform-registry.json` schema version 1 for platform IDs, wrapper mappings, and aliases. The dispatcher and both standalone/Workbench toolchain installers consume the registry.
- [x] Implement the Proteus.cmake dispatcher before `project()`; require explicit `PROTEUS_PLATFORM`, canonicalize `psvita` through the registry, and reject unknown IDs. Negative configure checks cover missing and unknown targets.
- [x] Implement explicit SDK root/toolchain overrides ahead of environment discovery, environment aliases and candidate-file discovery, with actionable unavailable-toolchain diagnostics. Synthetic dispatch fixtures and the PS3 C++ compiler override test pass; standalone Vita selection and alias link as ARM EABI5 ELF.
- [x] Add platform wrapper entry points for GameCube, Wii, Wii U, PS3, PS4, PSP, Vita, Android, Linux, Windows, original Xbox, Xbox 360 LibXenon/XSDK, Switch, 3DS, PS2, and Dreamcast. Missing SDKs fail during configuration; profiles without local SDKs remain unverified.
- [x] Discover SDK-supplied toolchain candidates, including PS3 PPU/PowerPC compiler paths, and include one selected vendor toolchain by absolute path. Tests cover explicit paths with spaces, compiler override, nested inclusion, and failure when the vendor file is missing; actual Wii U, PS3, and Vita profiles preserve vendor compiler selection. No target executable is run by these checks.
- [x] Implement the native Linux reference and Wii U/PS3 SDK adapters. Independent consumers and Engine targets compile/link for Linux, Wii U, and PS3 as recorded in `docs/platforms/status.md` and `docs/verification.md`; target hardware behavior remains separate.
- [ ] Create workspace/sysroots/<platform>/<abi>/<toolchain-id>/<profile>/usr/{include,lib,share}; separate host tools prefix.
- [ ] Preserve SDK compiler sysroot; add managed overlay to target package search roots; isolate pkg-config and host tools.
- [x] Propagate dispatcher variables through try_compile; test repeated inclusion, paths with spaces and missing SDKs.
- [x] Reject build directory reuse across incompatible targets/ABIs; generate a readable resolved toolchain fingerprint with compiler IDs/versions.
- [x] Test with fake SDK fixtures, native compiler, actual cross compiler and linked executable where available.
- [x] Resolve `ANDROID_NDK_ROOT` through the public dispatcher and compile/link a minimal arm64 Android executable with NDK r25b; the Android binary was inspected as AArch64 ELF and was not run on a device.
- [x] Prove host-only sentinel library cannot satisfy cross target find_package/find_library; prove target library can.
- [x] Document direct CMake use without Workbench or Runtime and validate the standalone installed dispatcher against an independent C++ project. A toolchain prefix and project path containing spaces configured, compiled, linked, and ran under the native Linux profile; console SDK builds remain separate. See `README.md` and `docs/verification.md`.

## M2 — Generic project and build services
- [ ] Implement workspace registry, process runner, structured logs, cancellation and artifact tracking.
- [ ] Import local projects; clone Git, select refs, branch/worktree; explicit authenticated fork action.
- [ ] Implement CMake configure/build/install/test adapter, preset selection, generator, flags, jobs and command preview.
- [ ] Support standalone, add_subdirectory, find_package, install/export, FetchContent and ExternalProject workflows; separate native generators.
- [ ] Add generic Make/Autotools adapters, then Meson/SCons as needed; no engine-specific tooling.
- [x] Test arbitrary external CMake project with no runtime linkage, including offline and failed build cases.

## M3 — Portlibs and community rebuilds
- [x] Define recipe/catalog/lockfile schemas, dependency DAG, cycle detection, host/target distinction, ABI cache identities, deterministic `proteus port-lock` output, and `proteus port-lock-check` drift validation. Lock operations fetch no sources and execute no recipes; cache reuse and transactional builds remain open. See `docs/verification.md`.
- [ ] Discover configurable community catalogs and SDK portlibs metadata; record source, license, revision and availability.
- [x] Add a validated read-only host-tool catalog and `proteus tool-list [PLATFORM] [--json]`, keeping host tools such as CafeGLSL and ReXGlue separate from target SDKs. Catalog listing never downloads or executes an entry; the SDK Manager does not yet install these tools.
- [ ] Implement use-existing, rebuild-from-source and custom-patch modes; require approval before executing imported scripts.
- [ ] Import source recipes, patch series and dependency constraints; pin sources and support offline cache.
- [ ] Stage installations, validate architecture, publish atomically to managed sysroots; ownership, collision checks, rollback, uninstall and rebuild.
- [x] Add an explicit local-source CMake port builder that uses the Proteus dispatcher, builds out of tree, installs into an isolated per-platform staging prefix, records installed files/toolchain fingerprint, and refuses to replace an existing stage. It does not fetch catalog sources or merge packages into the target sysroot; transactional publish and catalog recipe execution remain open.
- [ ] Generate/validate CMake config and pkg-config metadata; never write vendor SDK directories.
- [ ] Select and document JSON, XML, INI, glTF, image/audio/font, mesh, and archive providers; build or adopt only pinned, license-reviewed target packages.
- [ ] Record package discovery, configure, compile, linked consumer, runtime parse, and rendered-output status per SDK; keep parsers optional when projects do not use them.
- [ ] Reject project/export requirements unsupported by the selected target with named missing format, codec, renderer, or shader features; never silently strip content.
- [ ] Build zlib on Linux and Wii U; link separate consumer; repeat on PS3 when SDK available.
- [x] Add an independent `ZLIB::ZLIB` CMake consumer, run its compression round trip with Linux zlib 1.3, and compile/link it against devkitPro Wii U zlib 1.3.1 and PS3DEV zlib 1.2.13. Console ELFs were inspected, not executed; the Portlibs Manager has not rebuilt or staged these SDK packages.
- [x] Add an independent `PNG::PNG` CMake consumer, decode the sample mascot PNG on Linux, and compile/link consumers against Wii U libpng 1.6.55 and PS3 libpng 1.4.4. The PS3 probe uses explicit SDK header/archive paths because its `.pc` file retains an upstream CI prefix; its archive also needs explicit `m`. Console ELFs were not executed.
- [ ] Add SDL2 (2.x), raylib and Dear ImGui recipes; inspect existing community ports before patching.
- [ ] Add a PSPDEV package adapter or explicit SDK-native package adoption path for `psp-makepkg`; validate upstream SDL2 2.32.10-3 and image/mixer/net/ttf packages with independent consumers before marking PSP capabilities available.
- [x] Extend the portlib catalog/parser/UI with SHA256 and safe repository-relative patch-series metadata; record the experimental SDL2 2.32.10 OGC recipe for Wii/GameCube. The linked C consumers and parser traversal-rejection check pass; recipe execution/staging remains open.
- [x] Add `proteus port-prepare` to resolve a source recipe, copy an unpacked tree into a workspace-owned cache, and apply its ordered patch series with argument-vector process calls. `--port-revision` disambiguates multiple source recipes (including PS3 SDL 2.0.18 vs 2.32.10). Patch contents now contribute SHA-256 values to plan/cache identities. Fixtures verify copy-only mutation, in-tree symlinks, overwrite refusal, and revision selection; the PS3 SDL 2.32.10 series applied to an offline reconstructed unpatched source tree, and the result matched the existing compiled source tree. Recipe source builds remain a separate next step.
- [x] Extend source recipes with validated CMake option arrays, include each option in the resolver cache key, and let `port-build-cmake --port-revision` apply and receipt those options for an explicit local source tree. The manifest test rejects reserved toolchain overrides; a Linux CMake fixture verified the option reached configure/build/install and was recorded with revision and cache key. A PS3 SDL configure exposed missing `PSL1GHT` and libc/header settings; the manifest and SDK wrapper now select PSL1GHT, enable SDL libc checks, and expose the selected PPU/portlibs headers without replacing vendor flags. SDL test-only/haptic/HID/sensor components are disabled in OGC and PS3 recipes. PS3 SDL2 2.32.10 now builds and installs through `port-build-cmake`, and an independent `SDL_RenderGeometry` C consumer links against the explicitly selected staged package as PPU ELF. Target runtime/output and automatic fetch/patch-to-build orchestration remain open.
- [x] Add a pinned Android SDL2 2.32.0 source profile and compile/install the static arm64 library into a workspace overlay; the Engine and an independent C consumer link. APK packaging and device execution remain open.
- [x] Build pinned SDL2_image 2.8.4 with the stb PNG/JPEG backend for Android arm64 and link an independent installed Engine image consumer; decoding on device remains unverified.
- [x] Build pinned SDL2_mixer 2.8.0 with streaming WAV and minimp3 for Android arm64, include minimp3's CC0 notice, and link an independent installed Engine mixer consumer; playback remains unverified.
- [x] Build pinned SDL2_ttf 2.24.0 with bundled FreeType for Android arm64, include FreeType's FTL notice, and link an independent installed Engine TTF consumer; glyph output remains unverified.
- [x] Build pinned SDL2_ttf 2.24.0 for PS3 PPU against the SDK's FreeType 2.4.3 and zlib, integrate the Engine adapter, install the Engine package in a workspace overlay, and link an independent `Proteus::proteus-sdl2-ttf` consumer. The PS3 mixer consumer also links with the SDK's MikMod/Vorbis archives. Fresh GameCube/Wii Engine TTF target builds pass and Wii U is up-to-date. No text/audio output was run on console; PSP, Vita, and Xbox font profiles still need independent build evidence or a resolved SDK/compiler.
- [x] Build pinned SDL2_image 2.8.4 for PS3 PPU with stb PNG/JPEG decoding, install it to the Proteus-owned PS3 overlay, rebuild/install the Engine image adapter, and link an independent installed image consumer. PNG/JPEG decode results and output remain unverified on PS3 hardware.
- [x] Configure and link the full PS3 game testbed against Engine SDL2_image, SDL2_mixer, and SDL2_ttf support as a static PPU ELF; use `-O0` for the testbed translation unit after the default optimized compile exceeded the verification window. No console execution or media output has been checked.
- [x] Build a separate Android APK-native profile with shared SDL2 and static image/mixer/TTF companions; install the Engine and link the sample as `libmain.so` for AArch64/API 24, with `DT_NEEDED` on `libSDL2.so`. Gradle APK packaging and device execution remain unverified.
- [ ] Attempt console builds; validate linked samples and subsystem support, not just archive creation.
- [ ] Test dependency invalidation, conflicting packages, failed builds, wrong ABI and reproducibility.

## M4 — Extensible Workbench alpha candidate
- [ ] Implement Dear ImGui docking host application with SDL2/OpenGL reference backend.
- [ ] Add SDK, projects, portlibs/catalog, build config, queue, logs, artifacts and settings panels.
- [ ] Add dependency graph, source/patch diff, renderer lab, deployment profiles and persistent layouts.
- [ ] Provide extension registry and CLI parity; nonblocking jobs and cancellation.
- [ ] Demonstrate import-to-build-to-install workflow on Linux and Wii U; preserve reproducible manifests.

## M5 — Portable runtime system services
- [ ] Define independent core/system/filesystem/input/audio/threading targets and stable C ABI.
- [ ] Implement lifecycle, timing, memory, logging, files, threads, synchronization, input and audio on Linux and Wii U.
- [x] Add dependency-free monotonic nanosecond timing and severity-tagged C logging to `proteus-engine`; Linux behavior test passes and Wii U/PS3 C probes compile/link. Wall-clock conversion, callback routing, filtering, and target execution remain open.
- [x] Add an optional SDL2-backed C file service for binary read/write, size/existence queries, and owned-buffer release; host tests and installed C consumer pass, Wii U/PS3 consumers compile/link. Android packaged-asset reads rely on SDL paths, and platform writes require caller-selected writable paths.
- [x] Add an optional SDL2-backed C thread, mutex, condition-variable, and millisecond sleep service with explicit handle ownership and nonblocking try-lock results; host concurrency tests and an installed C consumer pass, and C ABI probes compile/link for GameCube, Wii, Wii U, and PS3. No target binaries were run; cancellation and platform runtime validation remain open.
- [x] Add a bounded versioned TCP frame protocol and persistent client/listener C API; Linux POSIX loopback exchange passes, Wii U SDL2_net plus PS3 PSL1GHT libnet compile/link probes pass. Short/fragmented transfers, malformed frames, runtime interface setup, and target network behavior remain unverified.
- [x] Make the Manager's nested native Engine configure explicitly select the Linux profile so it uses the POSIX socket backend. This fixes the prior SDL_net-specific bind failure; the complete Manager CTest suite, including the nested Engine TCP loopback test, now passes 34/34. See the 2026-12-22 entry in `docs/verification.md`.
- [x] Add the optional `proteus-debug-protocol` bounded JSON identity/log/performance codecs and session APIs when networking and JsonCpp are present. Protocol v2 uses a fresh host challenge, HMAC-SHA256 mutual handshake authentication, and authenticated telemetry frames; the pairing secret is not serialized. Linux vector/schema/loopback tests and Wii/Wii U/PS3 compile-link probes pass. Traffic remains unencrypted and Engine telemetry collection/Workbench integration remain open.
- [x] Add target-side debug TCP client and host accepted-session APIs for HELLO/CHALLENGE/AUTH/WELCOME and authenticated log/performance frame exchange. Linux loopback exercises mutual authentication, telemetry MACs and wrong-secret refusal; Wii/Wii U/PS3 compile/link probes pass. The native `proteus-debug-server` reads its pairing secret from the environment and binds to loopback by default. Network init is caller-owned; traffic is unencrypted and timeout/reconnect policy and UI remain open.
- [x] Document cache coherency at the graphics backend boundary and reject a generic allocator cache API until allocation and visibility semantics are established on each platform. GX and GX2 use their SDK resource operations; PS3 PPU-to-RSX visibility remains explicitly unverified. See `docs/engine/memory-cache-coherency.md`.
- [ ] Validate Wii U ↔ PS3 communication on devices, add transports for other platforms, and integrate the debug service with the Workbench.
- [x] Add a PNG-only libpng image fallback when SDL2_image is unavailable. Forced Linux fallback tests verify file/memory pixel equivalence and reject invalid/truncated inputs; PS3 libpng 1.4 compiles, the installed Engine package discovers PNG/zlib, and an independent C ABI consumer links. JPEG/WebP decoding and PS3 runtime output are not provided by this fallback.
- [ ] Account for endianness, alignment, cache coherency and limited memory; explicit unsupported features.
- [x] Add unaligned-safe C helpers for 16/32/64-bit big- and little-endian serialization, use them in all TCP frame adapters, and test exact bytes plus round trips on Linux; GameCube, Wii, Wii U, and PS3 cross-consumer probes compile/link. GPU cache coherency and resource alignment still require backend-specific verification.
- [x] Add a cross-platform aligned allocation/free C ABI with checked power-of-two alignment, allocation-size overflow handling, zero-size behavior, and no dependency on POSIX allocator APIs. Linux tests cover pointer alignment, data writes, invalid requests, and release; an installed independent C consumer links/runs; GameCube, Wii, Wii U, and PS3 C consumer probes compile/link. Cache flush/invalidate behavior and memory telemetry remain separate open work.
- [ ] Verify native sample with files, controller and audio; prioritize PS3 system backend next.
- [ ] Stabilize the Proteus-owned Godot-inspired math/value types, `Array`, `Dictionary`, `Variant`, component attachments, and Node2D/Node3D/NodeUI scene tree.
- [x] Exercise heterogeneous `Array`, `Dictionary`, and `Variant` value semantics in the host test and compile/link the same type probe for Wii U and PS3. This validates the current Proteus type implementation, not Godot ABI or serialization compatibility.
- [x] Defer components and child nodes added during `Node::process` until the next update, avoiding invalidated vector iterators; reject child removal during processing; host lifecycle test passes and the linked probe builds for Wii U/PS3.
- [x] Add a Linux SDL dummy-driver integration test for PNG-backed `TextureRect`, primary/GamePad `Button` routing, WAV playback, unsupported controller-speaker routing, and the disabled-video diagnostic. `scene_display_ui_routing` passes.
- [x] Compile/link UI+image consumers for Wii, Wii U, and PS3. The initial PS3 profile used the libpng fallback. A later Proteus-owned SDL2_image/SDL2_ttf profile adds stb PNG/JPEG and font support; the image, font, mixer, and full testbed consumers link. No console UI/audio output was run.
- [ ] Validate actual UI rendering/audio on emulators or hardware; verify optional MP3 decoder availability per SDK.
- [x] Add SDL keyboard and mapped controller action dispatch to SceneTree; focus and activate UI buttons, and use the path in the sample menu (host behavior tested; console hardware input remains unverified).
- [x] Add a portable VPAD-sample-to-SceneTree router with default A/B/D-pad actions, user binding overrides, selectable primary/GamePad targets, and calibrated GamePad touch; synthetic host samples pass, and the router compiles for Wii, Wii U, and PS3. Hardware input remains unverified.
- [x] Compile and link the sample menu through the installed Engine package for Linux, Wii, Wii U, and PS3; target execution and console packaging remain open.
- [x] Add `LineEdit` with JSON properties, focus, UTF-8 text entry, max-character limit, backspace, submit/change callbacks, SDL text-input routing, and SDL2_ttf drawing. Linux scene input/UI/JSON tests pass 3/3. Android keyboard/device behavior and GX2/RSX equivalents remain unverified.
- [x] Add an original generated 4×4 sprite atlas with idle/run/jump/coin rows and frame metadata to the Simple Sample; the platformer uses animated SDL texture regions with primitive fallback when image decoding is unavailable. Cross-target compile and Linux runtime results are pending this milestone pass.
- [ ] Continue NodeUI toward complete Editor-authored interfaces: typed serializable signals/NodePath, editable focus/cursor navigation, layout containers, ItemList, tab containers, FileDialog, and an Engine-backed live Editor viewport. The current viewport is still a preview; the Editor cannot yet rebuild itself inside itself.
- [x] Add bounded schema-v1 runtime scene JSON loading for supported runtime nodes; host unit tests and Linux/Wii/Wii U/PS3 installed-consumer compile/link pass. Add a cross-build scene JSON consumer probe and verify it links for Android arm64, GameCube, Wii, Wii U, PS3, and Vita; PS3 and Android build pinned JsonCpp 1.9.6 sources while devkitPro and Vita profiles use SDK packages. Target binaries remain unexecuted; Android APK packaging is also open.
- [x] Read testbed scene documents through SDL_RWops so Android APK scenes can use SDL's asset layer; Linux dummy-driver load verified and Android sample `libmain.so` now cross-links against the shared SDL2 APK profile. APK packaging and device execution remain unverified.
- [x] Load and render the project's bounded main scene from generated SDL2 app sources when scene JSON, UI, image, and font targets are installed; Linux generated-project smoke run passes. Android/console app execution remains unverified.
- [x] Route generated-project keyboard, pointer/touch, and SDL controller events into SceneTree through the Engine's shared SDL translator; wire starter Start/Exit button actions. Synthetic SDL translation and SceneTree tests pass, and generated apps compile; full-process event injection and physical console controllers remain unverified.
- [ ] Validate a controller-operable main menu across target consoles without dropping unsupported resources.
- [x] Fetch pinned Box2D 2.4.1 and Bullet 2.88, build/link consumer executables for Wii U and PS3; verify installed Wii U ODE and add PowerPC Box2D/ODE plus Switch Bullet relocatable probes. PS3 Bullet requires a compatibility `memory.h` shim mapping to `<string.h>`; runtime/hardware validation remains open. See `tests/portlib-probes/`, `docs/verification.md`, and `docs/engine/physics-ecs-evaluation.md`.
- [x] Replace the PS3 Bullet `/tmp` compiler-flag workaround with tracked `engine/compat/ps3/memory.h`, scoped to Bullet source, Engine adapter, and standalone consumer targets. Rebuilt all 157 PS3 Engine/Bullet steps and linked both the Engine C consumer and independent Bullet consumer with `CMAKE_CXX_FLAGS` empty; target execution remains unverified.
- [x] Evaluate pinned Box2D 2.4.1, Bullet 2.88, Jolt 5.2.0, and ReactPhysics3D 0.10.2 sources. Box2D/Bullet consumers link for Wii U/PS3; Jolt rejects Wii U PPC and uses unsupported `-pthread` on PS3; ReactPhysics3D builds for Wii U but fails consumer link on `posix_memalign`, and PS3 compile fails on unavailable `std::to_string`. No backend selected; see `tests/physics-probes/` and `docs/engine/physics-ecs-evaluation.md`.
- [x] Evaluate EnTT v3.14.0 and Flecs v4.2.0 against the C++17 console baseline with a parent/component consumer. EnTT consumers compile/link on Wii U and PS3; Flecs fails the Wii U upstream `execinfo.h` probe and remains unverified on PS3. No ECS is selected or integrated; Proteus scene serialization remains authoritative. See `tests/ecs-probes/` and `docs/engine/physics-ecs-evaluation.md`.
- [x] Add an opt-in Box2D 2.4.1 Engine adapter with Proteus-owned C++ and C 2D body/world APIs, no Box2D types in public headers, pinned `_deps` fetch and offline source override. Host physics/C ABI tests and installed C-only CMake consumer pass; Wii U and PS3 probe executables compile/link. Target runtime and hardware validation remain open.
- [x] Add an optional Box2D `PhysicsScene2D` bridge for Node2D box colliders, nested translation/rotation pose synchronization, scene JSON authoring, Inspector controls, and generated-app stepping. Linux Engine CTest passes 38/38; GUI builds and project generation tests pass; Wii U adapter/JSON and PS3 adapter compile/link. Positive non-uniform scale is accepted when resulting axes remain orthogonal.
- [x] Add type-checked live Box2D box resizing to the C++ and C APIs and apply Node2D scale edits to registered fixtures on the next scene step. Linux tests cover velocity preservation, invalid/stale handles, changed contact bounds, and scene-driven resizing; Android arm64, GameCube, Wii, Wii U, and PS3 consumers link, while Wii scene JSON also builds. Console runtime remains unverified.
- [x] Extend the Box2D Engine build and C consumer to Android arm64, GameCube, and Wii; pinned source archives and Proteus adapters compile, and the consumers link as Android AArch64 PIE and static big-endian PowerPC ELF32. Device/hardware execution remains open.
- [x] Add an opt-in Bullet 2.88 Engine adapter with Proteus-owned C++ and C 3D world/body APIs, RAII cleanup, pinned `_deps` fetch and offline source override. Linux simulation/C ABI tests and installed C-only consumer pass; Wii U and PS3 Engine source plus linked C consumer compile. The initial API supports axis-aligned boxes and spheres, position/linear-velocity queries, and stepping; target runtime and hardware validation remain open.
- [x] Add validated dynamic/static sphere creation to the Bullet C++ and C APIs; Linux box/sphere collision simulation and C ABI tests pass, and the updated C consumer compiles/links for Wii U and PS3. Console executables are not run; collision events remained open at this checkpoint. World and scene hinge support were implemented in later milestones below.
- [x] Add normalized quaternion set/get to Bullet 3D bodies through the C++ and stable C APIs; Linux tests cover normalization, zero/non-finite rejection, and stale handles, the installed C-only consumer runs, and target consumers relink for Android arm64, GameCube, Wii, Wii U, and PS3. Target execution and rotational collision behavior remain unverified.
- [x] Add finite-checked angular-velocity set/get to Bullet's C++ and stable C APIs; Linux simulation verifies angular velocity changes quaternion orientation, the installed C-only consumer passes, and C ABI consumers compile/link for Android arm64, GameCube, Wii, Wii U, and PS3. No target execution; collision response and rotational dynamics remain unverified.
- [x] Expose per-body friction and restitution through the Bullet C++ and stable C APIs with input validation; Linux tests verify elastic bounce and reduced sliding speed at higher friction, the installed C-only consumer passes, and C ABI consumers compile/link for Android arm64, GameCube, Wii, Wii U, and PS3. Target response remains unverified.
- [x] Add last-step collision contact snapshots to the Bullet C++ and C APIs with Proteus-owned handles and fields; host tests validate actual floor contacts and empty/out-of-range queries, and C ABI consumers compile/link for Android arm64, GameCube, Wii, Wii U, and PS3. No target runtime validation.
- [x] Add Y-axis capsule colliders to the Bullet C++ and C APIs with positive-radius/height validation; Linux checks invalid dimensions, body lifetime, and installed C-only package use, and updated consumers compile/link for Android arm64, GameCube, Wii, Wii U, and PS3. No target runtime validation.
- [x] Add closest-hit segment raycasts to Bullet's Proteus-owned C++ and C APIs; Linux tests cover capsule hits, misses, and invalid endpoints, the installed C-only consumer passes, and consumers compile/link for Android arm64, GameCube, Wii, Wii U, and PS3. No target runtime execution.
- [x] Add body position teleport through Bullet's C++ and C APIs, synchronizing motion/interpolation transforms and broadphase AABBs; Linux tests cover round-trip, non-finite input, and stale handles, the installed C-only consumer passes, and C ABI consumers compile/link for Android arm64, GameCube, Wii, Wii U, and PS3. No target runtime execution.
- [x] Add an optional Bullet-backed `PhysicsScene3D` bridge that discovers `PhysicsBody3DComponent`s on scene `Node3D`s, creates box/sphere/capsule bodies, synchronizes initial and simulated position/rotation, and retires bodies after node removal/disable. Collider properties persist through scene JSON and the Inspector; generated SDL2 projects step physics each frame when Bullet is available. Bullet-enabled Linux Engine tests pass 38/38; install consumer passes; adapter and runtime scene JSON compile/link for Wii U. Nested rigid transforms with translation, rotation, and uniform scale are tested; non-uniform/sheared transforms, console execution, and hardware behavior remain unverified.
- [x] Persist and expose Bullet scene-body friction, restitution, and 16-bit collision layer/mask settings through scene JSON and the Editor Inspector. Linux verifies material attachment, bitfield validation, collision rejection and restored contacts with reciprocal masks; Wii U and PS3 scene adapter compile/link, and Wii U also compiles the JSON loader. Hardware behavior remains unverified.
- [x] Support positive non-uniform box collider scale, and axis-aligned Y-capsule scale, by applying cumulative dimensions while preserving local scale; reject shear, non-uniform ancestors, and non-uniform sphere scale instead of approximating them. Linux tests verify contact with scaled geometry and explicit rejection; Wii U and PS3 physics scene adapters compile/link. Orthogonal non-uniform ancestors and live scene resizing were added in subsequent milestones; console runtime remains unverified.
- [x] Add optional Bullet hinge joints to the Proteus 3D world and C ABI with local pivots/axes, linked-body collision suppression, stale-handle validation, and automatic cleanup when either body is destroyed. Linux simulation/C ABI tests and Wii U/PS3 C consumer links pass; no target runtime validation.
- [x] Add UUID-referenced scene hinge components with JSON parsing, target validation, Inspector body selection/local pivots/axes, and runtime registration/cleanup. Linux Bullet CTest passes 38/38, GUI rebuild succeeds, and Wii U/PS3 scene adapters compile; console runtime remains unverified.
- [x] Add type-checked live collider resizing to the Bullet world/C ABI and apply Node3D scale edits to registered scene bodies on the next physics step. Linux C++/C tests cover all primitives, stale/wrong-shape handles, preserved velocity/hinges, and refreshed query bounds; scene tests cover transform-driven resizing. Android arm64, GameCube, Wii, Wii U, and PS3 C consumers link. Console runtime remains open.
- [x] Support positive orthogonal non-uniform ancestor scale when the composed body basis stays orthogonal; maintain correct local/world position, collider dimensions, and scene synchronization. Linux tests verify a scaled parent and reject a rotated child that introduces shear; Android arm64/GameCube/Wii/Wii U/PS3 scene adapters compile (Wii scene JSON also compiles). General shear support remains intentionally rejected, and target runtime is unverified.
- [x] Extend the pinned Bullet Engine build and sphere-capable C consumer to GameCube and Wii; all three Bullet archives, the Engine adapter, and consumer link to static big-endian ELF32 executables. No console execution; upstream `MAX_ITERATIONS` warning remains.
- [x] Cross-build Bullet 2.88 and the Proteus Engine adapter for Android arm64 with NDK r30; the sphere-capable C consumer links as an AArch64 PIE with Android system libraries only. APK packaging and device execution remain unverified.
- [x] Expose optional Lua, Box2D, and Bullet Engine builds in Workbench Build Settings and pass their switches through the manager's Engine-only CMake allowlist; native GUI build/link, all 15 host CTest cases, and a regression for physics-option acceptance pass. Options are session-only; persistence and fetch-enabled GUI builds remain open.
- [ ] Complete opt-in portlib build/install workflows for selected physics/ECS recipes. Box2D, Bullet, ODE, and the EnTT header-only candidate are cataloged with platform-specific source/package locations; EnTT is allowlisted only for Linux, Wii U, and PS3 based on consumer links. The Workbench still lacks a transactional builder for these entries, and target runtime integration remains optional.
- [x] Add a native Wii U GX2 scene UI renderer for Button backgrounds/captions, Label text, and TextureRect images across separate TV/GamePad passes. It uses cached GX2 meshes/textures and existing text/image ports; the GX2 UI source and link probe compile/link with devkitPPC.
- [ ] Validate GX2 scene UI pixels on Wii U hardware and complete GamePad input/audio routing. Runtime scene loading, per-display SceneTree input selection, SDL subtree preview, VPAD sample routing, and GX2 WHBGfx TV/DRC passes exist; live hardware input, GamePad speaker routing, and target output validation remain open.
- [x] Establish Lua as an optional SDK/application dependency and add a PS3 target compile/link probe; runtime integration and bindings remain open.

## M6 — Native graphics abstraction
- [ ] Define the complete graphics abstraction: resource and pipeline descriptions, recorded commands, synchronization and presentation across native adapters.
- [x] Evaluate pinned OpenSceneGraph 3.6.5 against every Engine CMake preset profile. Linux full-core build/consumer run and Android arm64 full-core build/consumer link pass. GameCube/Wii/Switch compile OSG objects but fail at upstream `GLExtensions.cpp` (`dlfcn.h` unavailable); Wii U/PS3/3DS fail CMake generation on desktop OpenGL paths; Vita lacks the selected OpenGL library; original Xbox is blocked by missing `lld`; remaining legacy profiles lack configured SDK toolchains. No console OSG library, link, or renderer support is claimed. Keep its OpenGL renderer separate from GX/GX2/RSX. See `tests/osg-probes/` and `docs/file-format-dependencies.md`.
- [x] Add the initial versioned `proteus/gfx.h` C ABI with SDL2 and OpenGL 3.3 profiles, RGBA8 textures, copied and updateable 2D/3D meshes with memory accounting and managed teardown, clear, selectable source-alpha blending, indexed draws and presentation; SDL and OpenGL pixel tests plus installed-consumer links pass. SDL explicitly reports depth testing unavailable; both profiles report programmable pipeline APIs and GPU-idle waits unavailable.
- [x] Add caller-owned color-clear adapters for GX (Wii/GameCube), GX2, and RSX; compile/link evidence is tracked per SDK, with presentation still caller-owned.
- [x] Add GX fixed-function indexed 2D triangles, including an RGBA8 textured path with vertex modulation and source-alpha blending, plus cross-target link probes for Wii/GameCube. State restoration, presentation, and target rendering validation remain open.
- [x] Expand the GameCube/Wii GX NodeUI renderer from Panel-only to themed Button, CheckBox, Label, TextureRect, TabContainer, and ScrollBox rendering, with optional SDL2_image and SDL2_ttf resources, clipping, cached texture cleanup, and visible focus borders. GameCube/Wii SDK builds and installed-package C++ consumer links pass; target pixels remain unverified.
- [x] Add a pixel-space GX scissor API that clamps signed rectangles to the 2047-coordinate hardware range and is honored by the colored/textured 2D and 3D paths. Host tests cover negative origins, edge clipping, empty rectangles, invalid extents, and large sizes; GameCube/Wii 2D and 3D consumer links pass. Rendered clip pixels and caller-state restoration remain unverified on hardware.
- [x] Add synchronous full-texture RGBA8 updates to owned GX textures. Updates drain prior GX draws, retile into the owned buffer, flush CPU cache lines, and invalidate the texture cache. Host tests cover repeated updates and invalid-pitch rejection; GameCube/Wii C and C++ consumers link. Runtime pixels and the synchronization stall cost remain unmeasured.
- [x] Make GX frame color clears reset the EFB depth buffer even if the previous pass disabled depth writes. The clear adapter enables depth writes before `GX_CopyDisp`; GameCube/Wii clear and 3D probes compile/link. Depth-clear pixels and state interactions remain unverified on hardware.
- [x] Add opt-in fixed-function GX 3D colored triangles and RGBA8 textured triangles, with caller-supplied libogc position/projection matrices and depth testing. GameCube/Wii C link probes and host RGBA8 tiler tests pass. Materials beyond vertex-color modulation, matrix/runtime behavior, EFB depth setup, and hardware output remain unverified.
- [x] Report the selected native backend and implemented clear capability through the stable C ABI; experimental GX/GX2 draw adapters remain separate from generic capability claims.
- [x] Add SDL2 indexed colored/textured 2D triangles and a basic 3D MVP projection with painter-order submission; Linux pixel tests pass and console SDL ports compile/link the consumer.
- [x] Homogeneously clip SDL 3D triangles against all six clip planes so near-plane-crossing geometry retains its visible portion; software pixel tests cover partial and fully clipped triangles.
- [x] Sort glTF mesh instances far-to-near on profiles without depth testing, using clip-space instance origins; SDL software rendering regressions pass. This improves opaque overlap but does not replace a depth buffer for intersecting meshes or transparency.
- [x] Add perspective and orthographic `Camera3D` projection, serialized scene properties, and Inspector controls; scene loader and software raster regressions pass.
- [x] Apply visible `DirectionalLight3D` nodes as CPU Lambert diffuse vertex lighting for static glTF meshes, with generated face normals when a mesh omits normals and a small ambient floor; preserve the shared graphics vertex ABI. Full PBR and GPU lighting remain open.
- [x] Implement an optional Linux OpenGL 3.3 reference renderer with colored/textured 2D triangles and depth-tested 3D MVP triangles; Mesa offscreen pixel test and installed consumer pass.
- [x] Add managed RGBA8 render targets to the portable facade with explicit capability reporting, SDL target-texture and OpenGL framebuffer implementations, sampling after the render pass, and native pixel tests. Console profiles compile/link the C ABI but runtime availability remains renderer dependent.
- [x] Add opt-in Wii U build-time CafeGLSL generation for four color/textured clip-space/MVP shader pairs with compiler/source fingerprints and installable `.gsh` output; CMake command wiring passes a local fixture compiler, while actual CafeGLSL compilation and GX2 loading remain unverified.
- [x] Catalog the CafeGLSL v1.0.0-rc1 Linux x86_64 host compiler with its published release URL and SHA-256, separate from the Wii U runtime library. This is a pre-release, catalog-only entry; it has not been downloaded or executed and does not change the authentic-shader validation gate.
- [x] Add engine-local CMake presets for Linux, Android arm64, GameCube, Wii, Wii U, PS3, original Xbox (nxdk), and Xbox 360 libxenon. They dispatch through the public Proteus toolchain and isolate each target build/workspace. Fresh SDK-enabled builds remain individually gated by installed SDK packages and dependency sources.
- [x] Fix SDK-generated PS3 SDL2 config relocation in the Proteus `FindSDL2` module; `$PS3DEV` compiler selection was verified and the RSX renderer plus PS3 link probe compile/link with the current local SDK. At that checkpoint the installation lacked SDL2_image and SDL2_ttf; later PS3 workspace recipes now build both. SDL2_net remains unavailable in the inspected SDK.
- [x] Propagate the PS3 SDK's `pthread` library through Proteus's imported SDL2 target; a missing static dependency broke `proteus_sdl2_portlib_test` against the PS3 SDL 2.32.10 workspace port. The smoke executable and all configured targets in that PS3 Engine build now compile/link; it uses a separate overlay from the SDL2_ttf testbed profile. No PS3 runtime output was tested.
- [x] Add an experimental WUT GX2 indexed clip-space colored/textured-triangle adapter consuming caller-loaded `WHBGfxShaderGroup`, with GX2R-managed meshes, RGBA8 textures, and allocation-size reporting; Wii U compile/link probes pass, with runtime rendering and GPU lifetime unverified.
- [x] Add opt-in GX2 viewport/scissor, full-Z clip convention, depth test/write, and source-alpha blend state setup for color target 0; WUT compile/link probe passes, state behavior remains unverified on target.
- [x] Normalize GX2 display and offscreen clear-color handling to reject non-finite channels and clamp finite RGBA channels to [0,1], matching RSX semantics; host state test passes and Wii U GX2 renderer plus consumer rebuild/link pass. No target output was run.
- [x] Add synchronous full-texture RGBA8 updates for owned GX2 and RSX textures, with GPU-use waits, cache visibility handling, RSX channel conversion, and a host row-pitch/conversion test; Wii U and PS3 compile/link evidence is recorded in `docs/verification.md`. Dynamic updates and video output remain unverified on hardware.
- [x] Add colored/textured GX2 mesh draw entry points using column-major MVP uniform blocks and two more optional shader pairs; Wii U compile/link probe passes, authentic shader compilation and target transforms remain unverified.
- [x] Add owned Wii U RGBA8 plus D24S8 GX2 render targets, a borrowed sampleable texture view, bind/clear/end calls, GPU completion/cache invalidation, memory accounting, nested-pass and feedback-loop guards; WUT target and installed C/C++ consumer probes link, host tests cover state rules.
- [ ] Complete the native GX2 backend; immediate mesh/texture/target destruction now drains queued draws, but state restoration, authentic shader compilation/loading, lower-latency deferred retirement, and display validation remain open.
- [ ] Establish native shader packaging, resource lifetime tests and memory budgets. GX2 and RSX now track/limit live mesh, owned texture, and render-target payload bytes and expose current/peak stats; Linux tests budget rejection, release, peak tracking, and concurrent reservations, while Wii U/PS3 installed C/C++ probes link the new APIs. Host GLSL source-contract, syntax, and stage-link tests now pass for all four GX2 shader pairs. Authentic CafeGLSL/GFD output, hardware fence behavior, transient GX2R alignment allocations, and shader/runtime overhead remain open.
- [x] Add an experimental PS3 RSX indexed colored/textured mesh path with SDK `cgcomp` Cg assets, clip-space and column-major MVP shaders, RSX-memory resources, viewport/scissor/depth/blend setup, and an installed package consumer link probe. Target rendering, authentic redistributable shader workflow, and state restoration remain unverified; pipeline, mesh, texture, and target destruction now wait on the associated context's `rsxFinish` fence.
- [x] Add owned PS3 RSX A8R8G8B8 plus Z24S8 offscreen targets with a borrowed texture view, context bind/end calls, explicit clear-on-begin, texture cache invalidation, and memory accounting; PS3 shader generation and installed target consumer link probe pass. Host CTest covers shared RGBA-to-ARGB packing. Target rendering and hardware fence behavior remain unverified.
- [x] Reject PS3 RSX draws that sample the currently active offscreen target, matching the GX2 feedback-loop guard; a focused host predicate test and PS3 RSX source/consumer compile-link pass. Target feedback behavior remains unverified on hardware.
- [x] Add a PS3 RSX scene UI adapter for Button backgrounds, TextureRect aspect modes, and optional SDL2_ttf Label/Button text; the PS3DEV source/link probe and an independent consumer against the installed Engine package build. SDL2_ttf 2.24.0 is now built in a Proteus workspace overlay and its consumer links, but native text output has not been run or visually validated.

## M7 — Graphics compatibility
- [ ] Implement documented OpenGL/GLES subset with explicit unsupported operations.
- [x] Add an optional native Vulkan 1.0 offscreen reference renderer with indexed clip-space colored triangles and synchronous RGBA8 readback; lavapipe pixel test and installed consumer pass. Swapchain presentation, textures, depth, and cross-platform profiles remain open.
- [ ] Define a Vulkan-inspired portable facade with an explicit feature matrix; do not imply Vulkan call/API conformance.
- [ ] Evaluate restricted Vulkan-call facade separately; no full Vulkan or GL conformance claims.
- [ ] Add shader tooling, capability matrix and renderer lab samples.

## M8 — Target-side ImGui
- [x] Integrate optional Dear ImGui 1.91.9b SDL2 platform/SDLRenderer2 backend behind Proteus C ABI contexts; compile/link on Wii, Wii U, PS3, and Android arm64 installed-package consumer. Android probe emits SDLActivity-compatible `libmain.so`; visual output, font atlas validation, and hardware input remain open. The current PS3 SDL2 headers are 2.0.13, so CMake now skips the SDLRenderer2 target when its required geometry API is absent.
- [x] Implement an optional PS3 `Proteus::proteus-imgui-rsx` renderer using the official SDL2 platform backend for event/time input and Proteus RSX indexed textured draws for ImGui command lists. Add clip/scissor separation and range-based indexed draw APIs; PS3 backend source and standalone link probe compile/link. Installed consumer verification, visual output, and hardware input remain open.
- [x] Implement `Proteus::proteus-imgui-gx2`, SDL2 event/time input, RGBA font/texture upload, clipped indexed range draws, C ABI, and an installed C consumer. Wii U devkitPPC 16.2.0 build/link and independent installed-package link pass. This is compile/link evidence only; visual output, texture sampling, touch/controller behavior, and GamePad display rendering remain open.
- [ ] Validate font atlas, texture IDs, indexed draws, clipping, blending and input on Linux and Wii U hardware/emulator.
- [ ] Validate the RSX ImGui renderer on PS3 hardware/emulator; no target GUI dependency is linked into the host Workbench.

## M9 — Platform expansion
- [ ] Advance PS3 runtime and RSX hardware validation as priority after Wii U.
- [ ] Add GameCube/Wii GX, PSP GU, Vita GXM, PS4 supported SDK graphics, Android GLES/Vulkan and later Windows.
- [ ] For each platform record SDK discovery, configure, compile, link, package, emulator and hardware status separately.
- [x] Rebuild the configured Engine target sets for GameCube, Wii, Wii U, PS3, and Android arm64; record compile/link evidence and missing Android runtime dependencies in `docs/verification.md`. This does not validate packaging, target execution, or hardware output.
- [x] Build the Proteus Engine and SDL2 sample/consumer targets for the locally installed VitaSDK; resolve Vita's static SDL2_image codec dependencies from target pkg-config, relocate its embedded `/usr/local/vitasdk` search prefix, and add the SDL2_mixer `libmodplug`/C++ dependencies omitted from `SDL2_mixer.pc`. Engine and media/UI consumers link as ARM EABI5 ELFs; no VPK or device run is claimed.
- [x] Recheck the target-only pkg-config fallback against PS3DEV: rewrite its stale upstream CI prefix, omit duplicate SDL2 archive flags already represented by imported targets, and link the SDL2 portlib, libpng image, and SDL media/UI consumers as PPU ELFs. Target execution and playback remain unverified.
- [x] Recheck the SDL2 companion CMake-config path with Wii U devkitPro GCC 16.2.0; link the SDL2 portlib check, SDL UI/image consumer, and GX2 geometry probe as Wii U ELFs. SDK config targets remain preferred and no console execution is claimed.
- [x] Rebuild current-source Engine targets for Android arm64, GameCube, Wii, Wii U, PS3, 3DS, and Switch, plus the NXDK Engine/SDL UI profile; record compile/link-only evidence. PSP and Vita remain unavailable because compiler paths are absent, and no target was executed. See the 2026-12-22 verification entry.
- [ ] Validate portable sample and portlibs; document unsupported features and memory limits.
- [ ] Allow incomplete additional platforms to remain experimental without blocking unrelated builds.

## M10 — Dual alpha release gate
- [ ] Runtime: independently installable libraries; Linux and physical Wii U sample with graphics, input, audio, filesystem, threading and ImGui.
- [ ] Runtime: restricted GL compatibility and native Vulkan reference where available; documented capabilities.
- [ ] Workbench: GUI and CLI end-to-end local/Git import, SDK selection, community recipe rebuild, dependency resolution, configure/build/cancel and artifact inventory.
- [ ] Demonstrate separate external CMake consumer without runtime dependency and portable sample with runtime dependency.
- [ ] Publish exact versions, reproducible instructions, test evidence, known limitations and separate alpha status for both deliverables.
- [ ] Both alpha gates pass before Godot-specific work; hardware unavailable means blocked.

## Post-alpha — Separate Godot Console initiative
- [ ] Validate Wii U and PS3 runtime capability before respective engine port.
- [ ] Revisit the Godot 4.3 source pin (now upstream-unsupported) and document whether the integration is a compatibility experiment or moves to a maintained release; do not silently change the baseline.
- [ ] Create a separate Godot integration repository; implement a generic SCons adapter and compile a reviewed, license-audited Godot build before platform adapters.
- [ ] Audit candidate modules, dependencies, notices, and source/build constraints file by file; `godot-cpp` alone does not provide the Engine or scene runtime.
- [ ] Prototype bounded scene/resource import; report unsupported Godot nodes, scripts, formats, and renderer features instead of silently dropping them.
- [ ] Add platform OS/display/audio/input adapters, headless runtime, PCK loading and GDScript, then limited 2D/basic 3D rendering.
- [ ] Prototype Godot ShaderLanguage subset to Linux GLSL and Wii U GX2 offline shaders; block general RSX custom shaders until a redistributable, validated compiler exists. Document Wii GX fixed-function material limits.
- [ ] Build debug/release templates, matching editor export registrations and native packages.
- [ ] Verify exported games on physical Wii U and PS3; document limitations.

## M11 — ProteusSDK project model (full scene editor remains post-alpha; Proteus-native)
- [ ] Review and stabilize the versioned `proteus.project` JSON schema, compatibility policy, and path/security rules.
- [ ] Implement shared manifest parsing, validation, project discovery, CLI JSON output, and malformed-project diagnostics.
- [ ] Implement GUI project browser and create/open workflows without mixing SDK Manager operations into project settings.
- [ ] Define a versioned scene document with lifecycle, ownership, transforms, resource references, and serialization rules.
- [ ] Load and save an empty `Node` scene, then add `Node2D`, `Node3D`, and `Control` roots.
- [ ] Add sprite/texture and audio node/resource vertical slices with portable samples and per-target evidence. Current scene controls include TextureRect/Button/Label; inherited Theme rendering is available through SDL2, GX, GX2, and RSX adapters, with Linux software-render tests and console compile/link evidence. GX, GX2, and RSX draw Button, CheckBox, Label, TextureRect, TabContainer, ScrollBox, and ItemList when image/font dependencies are linked. ItemList has owned rows, bounded selection, JSON loading, selection signals, mouse/touch selection, focused keyboard/gamepad navigation, and Workbench Inspector editing/preview. Full Inspector authoring for other Controls, theme serialization, and console pixel validation remain open; console renderers report an explicit error above 116 visible rows.
- [ ] Add hierarchy/inspector editing, resource preview, undo/redo, and save/reopen tests.
- [ ] Make the Editor viewport a complete interactive scene authoring canvas. The Engine-backed Project Editor loads the saved scene into a live 2D NodeUI viewport, resolves project-relative TextureRect assets, supports direct move/resize, project file navigation, typed resource selection, texture Quick Select, ColorRect color editing, add/remove, save, and Undo/Redo. The ImGui frontend has its own scene preview and matching file/asset/color controls but does not yet display decoded TextureRect pixels or use the Engine renderer. A full Godot-style toolbar/grid/zoom, the remaining Control/resource authoring, and a 3D viewport remain open. See `docs/verification.md`.

## M12 — ProteusSDK v1.0 release candidate
- [ ] Pass both M10 alpha gates and M11 project/scene acceptance checks.
- [ ] Validate clean install, independent Engine consumer, build-only external CMake project, and portable SDK-selected project workflow.
- [ ] Publish exact versions, migration policy, licenses, known limitations, reproducible commands, and evidence by verification stage.
- [ ] Mark unavailable hardware/SDK validation explicitly; do not waive required alpha evidence.

## M13 — ProteusSDK Editor bootstrap preview (owner-directed early slice)
This initial project/editor shell is allowed before alpha by explicit project
direction. It does not waive M10, begin Godot integration, or claim scene
runtime support.
- [x] Add schema version 1 `proteus.project` metadata and safe empty-directory initialization with manifest round-trip tests.
- [x] Generate a CMake C++ starter that links `Proteus::proteus-engine` and the SDL2 support layer, creates a window/renderer, and copies sample assets; targeted initialization test passed.
- [x] Add the initial Editor screen, metadata form, manifest loading, project file list, scene-tree scaffold, build actions, and explicit viewport limitation; the initial host GUI target compiled before docking support.
- [x] Document component milestones and Godot MIT/third-party notice boundaries.
- [ ] Exercise the Editor project wizard and loaded-project screen interactively; verify save/reload and malformed-manifest repair.
- [x] Verify the generated starter compiles and links on Wii, Wii U, and PS3; packaging, emulator, and hardware status remain separate.
- [ ] Add bounded project discovery/browser, asset indexing, and per-project build-profile persistence.
- [ ] Implement scene parsing/loading and an actual Editor viewport only after runtime scene/render interfaces are defined.

## M14 — Dockable Proteus Editor workspace
- [x] Separate the Editor workspace from the SDK Manager screen.
- [x] Enable docking, independently resizable Editor panels, and a hideable Output panel; store ImGui layout under the Proteus workspace.
- [x] Create the initial layout with Project Files and Scene Tree on the left, Viewport/Output in the center, and Inspector on the right; preserve subsequent user layout edits.
- [x] Add separate Project Settings and session Build Settings windows.
- [x] Pin the host GUI to Dear ImGui's matching docking tag.
- [x] Limit the Editor target picker to Linux, Android, Wii, Wii U, and PS3; Android APK support is separately gated on Gradle/SDK prerequisites.
- [x] Split the secondary Managers workspace into SDK Manager and Portlibs tabs.
- [x] Compile the GUI against the updated pinned dependency.
- [x] Add an Engine-backed Project Manager configure/build preset and connect its NodeUI viewport directly to the project's serialized scene. The live viewport loads project images, supports selection, drag/resize, Inspector save, Undo/Redo, and basic node insertion/removal; evidence and remaining limits are in `docs/verification.md`.
- [ ] Interactively verify docking, output collapse/restore, dialog behavior, and layout persistence.
- [ ] Enable the Portlibs build button only after staged source builds and package ownership are implemented.

## M15 — PS3 and Xbox compiler probes
- [x] Re-run the PS3 C++ path regression fixture and a real PS3 C/C++ configure/build/link/architecture probe.
- [x] Detect NXDK's `nxdk-cc`/`nxdk-cxx` wrappers and set `NXDK_DIR` for its vendor toolchain; add a synthetic toolchain fixture.
- [x] Inspect local `nxdk-link`, `nxdk-lib`, and `nxdk-cmake`; record that they are linker, archive librarian, and host-CMake wrapper respectively. See `docs/platforms/nxdk.md`.
- [x] Provide LLD 18.1.3 from an isolated host package extraction; build NXDK's missing C++ runtime in a workspace SDK overlay; link Proteus-dispatched C and C++ Xbox executable probes. No global SDK/tool install was changed and no binary was run.
- [x] Let the Workbench discover host LLD on PATH or under Android NDK environment roots and pass it to nested CMake configure/build processes. A fixture verifies the process environment, and `sdk-verify` passes C/C++ compile/link with the workspace NXDK overlay.
- [ ] Complete the NXDK C++ runtime overlay workflow in SDK Manager and link an SDL-backed Engine application before listing Xbox as a supported Editor target.
- [x] Integrate the experimental SDL2 2.32.10 NXDK port into a Proteus Engine cross build: the SDL2 consumer exercises the stable C graphics facade's capabilities, RGBA8 upload, colored/textured indexed geometry, mesh and present calls, opens/queues PCM audio, and links as PE32. The complete default Engine target set builds, and the core hello sample links as PE32. NXDK's no-SAL define is propagated by the imported target; the SDL geometry renderer and C ABI facade compile with exceptions disabled. Linux dummy-backend execution passes the graphics/audio-queue smoke. The hello is not an SDL-rendering sample and no Xbox executable was run. Image-file decoding, companion media libraries, and target display/input/audio validation remain open.
- [ ] Build and run a native Xbox 360 sample with the maintained `xenosworks/xsdk` profile, record XEX packaging evidence, and validate the Proteus Xenos adapter on an RGH/JTAG console; do not count ReXGlue as native Xbox 360 support.
- [x] Wire the Engine hello example to XSDK's upstream `xsdk_add_xex()` helper with a Proteus title ID/name. This is unbuilt integration because no XSDK compiler is installed; keep the sample compile/link/XEX validation gate open.
- [x] Reassess the current XSDK graphics and SDL split: upstream XSDK provides direct Xenos GPU and XEX CMake APIs; SDL-xenon 3.4.10 supplies audio/controller/platform services but no video renderer. Record a Proteus graphics-adapter plus optional SDL2 compatibility path in `docs/platforms/xbox360.md`; no Proteus XSDK compile/link/runtime result is implied.
- [ ] Reconcile LibXenon and XSDK capabilities separately, including rendering, storage, network, audio, controller input, deployment, and required console boot state.

## M16 — Sample assets and default SDL2 project
- [x] Add original Proteus mascot/logo assets, an embedded GUI pixel icon, PCM WAV music, licensed font data, JSON and glTF fixtures, and a descriptive sample scene.
- [x] Make the game testbed default run load and display image/font data, play WAV through SDL2_mixer or queued SDL2 audio, and report JSON/glTF data when their parsers are enabled.
- [x] Make `proteus --init` generate a windowed Engine/SDL2 CMake app, copy the sample assets, and install assets/scenes beside the executable.
- [x] Run native dummy-driver sample checks and link the testbed and generated `--init` project for Wii, Wii U, and PS3; run the generated project smoke app on Linux.

## M17 — Project export menu and homebrew packaging
- [x] Add a Project → Export Project screen that distinguishes launcher/homebrew output from installable package output.
- [x] Implement Wii DOL and Wii U ELF/RPX Homebrew Launcher folders, metadata, icons, assets, scenes, and WUHB output.
- [x] Implement PS3 SELF and PSL1GHT homebrew PKG workflows using selected SDK tools and the project application ID.
- [x] Build DOL, WUHB, SELF, and PKG artifacts; their emulator/device install and launch checks remain pending.
- [ ] Add validated Wii WAD and Wii U WUP installers.
- [ ] Discover arbitrary CMake executable targets and export artifacts beyond the starter and bundled testbed.
- [ ] Run the sample on each console in an emulator or on hardware; scene data is not yet parsed into Engine Node objects.

## M18 — Engine input, sensors, haptics, and device output
- [ ] Implement the stable C input API, device/hot-plug registry, action maps, remapping, profile loading, sensor samples, capability reporting, and SDL2/Linux reference backend.
- [ ] Add virtual-device/replay tests for mappings, dead zones, disconnects, sensor units/transforms/timestamps, player assignment, and output capability errors.
- [ ] Add Android NDK phone sensors and compare their units/timestamps with SDL controller sensors.
- [ ] Add native GameCube/Wii WPAD/PAD and Wii U VPAD/KPAD adapters; expose motion, IR, extensions, touch, rumble and battery only where the SDK reports them.
- [ ] Add PS3 cellPad buttons/pressure/SIXAXIS/rumble; track Move/GEM and camera as separate optional devices.
- [ ] Build a Controller Lab sample for hot-plug, normalized/raw controls, remapping, sensor visualization, haptics, and capability inspection.
- [ ] Add Wii Remote speaker effects and the Wii U GamePad's second render/audio output after the base audio and display interfaces exist.
- [ ] Add distinct Xbox GDK/GameInput, PS4, and PS5 profiles only with available SDK access, licensing review, and platform test evidence; keep nxdk/original Xbox separate.
- [ ] Validate Bluetooth/generic HID per SDK. Prefer OS/SDK pairing and drivers; SDL mapping files do not implement Bluetooth transports.
- [ ] Add timestamped raw WPAD motion samples, including Nunchuk sensor data where libogc reports it; implement trace-tested, opt-in shake/swing/tilt gesture recognizers and validate thresholds on real remotes. The existing snapshot adapter is not gesture support.
- [ ] Validate devices and output on physical hardware; compile/link evidence alone does not establish pairing, sensor quality, speaker output, or haptics.
- [x] Translate SDL2 controller accelerometer and gyroscope events into the C input ABI, adding timestamp support through a v2 poll payload that preserves the v1 struct layout; synthetic Linux acceleration event test passes. This does not add sensor sampling, calibration, or console sensor adapters.
- [x] Expose SDL GameController mapping-string and mapping-database file APIs through the C bridge; Linux virtual-joystick test confirms a supplied mapping makes the device recognizable. Persistent profile UI and target port behavior remain open.
- [x] Expose mapped controller open/close, stable instance-ID query, sensor capability query, and sensor enable calls. Linux virtual-controller test verifies lifecycle and explicit unsupported-sensor reporting; real sensor activation remains unverified.
- [x] Expose basic SDL controller rumble capability and duration calls; Linux virtual-controller test verifies absent output is reported unsupported. Physical haptic strength/timing remain unverified.
- [x] Add an SDL-independent C action-map evaluator with device/control/modifier filters, ordered bindings, normalized axis dead zones, scale and invert; integrate remapped navigation/accept actions into SceneTree. Linux unit tests and an installed-package consumer cover matching, releases, dead zones, invalid input, and C/C++ linking; persistence and Editor profile controls remain open.
- [x] Add an SDL-independent bounded device registry to the stable input C ABI. It records adapter-defined connected IDs, device type, capability bits, and player assignment, with explicit duplicate, missing-device, and capacity results. The SDL bridge can apply controller/joystick add/remove events and reports SDL-queryable capabilities; native adapters still require caller updates. Host virtual-controller tests and installed-package C consumers cover registration, lookup, assignment, removal, invalid values, duplicates, and capacity. `proteus-input` and `proteus-sdl2` compile/link for GameCube, Wii, Wii U, PS3, and Android arm64. Names/persistence and all target runtime validation remain open. Full Engine CTest passed 44 tests; the loopback network test was explicitly skipped by the sandbox-aware test guard.
- [x] Add an optional Android NDK sensor adapter for accelerometer and gyroscope queues, availability, sampling, and samples with explicit nanosecond monotonic timestamps. NDK arm64 compile/link passes; batching is explicitly unsupported at API 24, and device sensor delivery and coordinate transforms remain unverified.
- [x] Add a WUT VPAD channel-0 GamePad snapshot adapter for button edges, sticks, calibrated touch, SI-converted acceleration/gyro, battery/headphone status, and bounded binary rumble. Wii U devkitPPC build and linked C ABI probe pass; device behavior, transforms, and calibration remain unverified. KPAD/Wiimote and other controller adapters remain open.
- [x] Add a PSL1GHT `cellPad` adapter for mapped controls, normalized sticks, raw pressure/SIXAXIS values, device capability checks, pressure/sensor mode controls, and capability-checked rumble. PS3Dev PPU compile and C ABI link probe pass; device behavior and SIXAXIS units remain unverified.
- [x] Add libogc PAD and WPAD channel scans for GameCube and Wii, including button edges, normalized PAD sticks/triggers, calibrated extension axes, Wii expansion type, motion/gravity and IR snapshots, and basic rumble. Wii and GameCube C ABI probes compile/link; pairing, sensor/IR calibration, unit conventions, and output remain unverified.
- [x] Add the SDL2 Controller Lab diagnostic with startup enumeration and hot-plug capability reporting, normalized button/axis and sensor events, optional mapping-file load, and accept-button rumble gated on reported support. A bounded dummy-driver host startup smoke passes; no physical-device behavior is claimed.
- [x] Add a dependency-free versioned text codec for portable action-binding profiles, with caller-owned bounded decode, canonical encode, strict binding validation, and a C ABI round-trip/capacity/version test. Filesystem adapters remain responsible for reading and writing profile files.
- [x] Add a C-only profile API link probe and build it for GameCube, Wii, Wii U, PS3, and Android arm64; this verifies public C linkage only, not target profile execution.
- [x] Add an optional SDL2 file adapter for profile load/save with a 1 MiB input bound, preflight capacity reporting, and malformed-file rejection. Host file round-trip and an independent installed C consumer pass; the adapter and C link probe build for GameCube, Wii, Wii U, PS3, and Android arm64. Overwrite atomicity is left to callers.

See [Engine input and device output roadmap](docs/engine-input-roadmap.md) for platform capability notes and API references.

## M19 — Rendered sample and Android APK export template
- [x] Extend the Engine sample to load a small Wavefront OBJ mesh and render it as animated, image-textured indexed 3D geometry through the existing SDL2 bridge; document its painter-order limitations.
- [x] Add a valid `proteus.project` manifest so the sample can be opened directly in the Proteus Editor and sent through its build/export flows.
- [x] Add a reusable SDL2 Android Gradle project template that builds the sample CMake target as `libmain.so` and stages its assets into the APK.
- [x] Add Editor export actions for a Linux application folder and a bundled-sample Android debug APK, including ABI/API selection.
- [x] Rebuild/install the Engine and compile/link the sample for Linux, Wii, Wii U, and PS3; export Linux folder, Wii DOL folder, Wii U Homebrew Launcher folder, and PS3 SELF folder. Runtime/hardware and PS3 PKG validation remain separate.
- [ ] Verify the Gradle APK build with Android SDK platform 35, the project Android NDK profile, and a matching SDL2 Android source checkout.
- [ ] Install/launch the APK on an emulator and physical Android device; verify video, texture upload, input, font and WAV output.
- [x] Add the pinned cgltf 1.15 Engine importer, convert static glTF scene meshes/transforms/material references into Proteus-owned data, and connect the bundled textured fixture to the SDL sample (Linux, Wii, Wii U, and PS3 compile/link verified; runtime rendering remains unchecked).
- [x] Add optional `Proteus::proteus-scene-gltf` rendering for static `MeshInstance3D` scene nodes through `Proteus::gfx`, including cached indexed meshes, external base-color textures, glTF node transforms, and Proteus global transforms. Textured software-renderer output passes on Linux; Wii, Wii U, and PS3 module compile passes; console executable linkage and runtime remain unverified.
- [x] Drive static glTF scene rendering from the first visible `Camera3D`, with validated perspective fields, composed camera transforms, and device-sized viewport projection. Linux software-renderer raster tests pass; Wii, Wii U, and PS3 module compile evidence is recorded separately.
- [x] Refresh the Proteus mascot and wordmark, update the embedded Workbench icon and exported launcher icon asset, and add a short SDL2 startup splash to the sample (Linux, Wii, Wii U, and PS3 compile/link verified; display output remains unchecked).
- [x] Provide a depth-buffered OpenGL facade profile and verify scene glTF occlusion against the SDL painter-order profile; SDL still lacks depth buffering, and console scene rendering has not yet been validated through a common display pipeline.
- [ ] Run the imported fixture visually on Linux, then compile/link and run it per target before marking console or Android glTF support.
- [ ] Add runtime scene loading, resource lifecycle, audio mixing and platform input APIs before treating the sample as a full engine showcase.

## M20 — Proteus scene document builder (Editor slice; runtime remains gated)
- [x] Define schema version 1 scene JSON with `Node`, `Node2D`, `Node3D`, and `Control` root choices, a bounded tree, and string node properties.
- [x] Add validated scene loading and atomic saving to the shared host project service; reject unknown node types and unsafe relative paths.
- [x] Add Editor Scene → New/Save and a Scene Tree that adds child nodes, selects nodes, and shows name/type in Node Inspector.
- [x] Add bounded scene snapshot undo/redo to the Editor, with Ctrl+Z/Ctrl+Y and Scene menu actions; host tests cover undo, redo, unchanged snapshots, and redo-branch invalidation. Interactive keyboard/focus behavior remains to verify.
- [x] Add Scene Inspector move-up/down and indent/outdent operations with index-path tracking; host tests cover reorder, reparent in/out, and root rejection.
- [x] Add persistent UUID node IDs with legacy-scene migration and runtime preservation; manager and Engine parser tests cover identity, uniqueness, and round-trip.
- [x] Save dirty scenes as atomic workspace-local recovery snapshots, periodically during edits, and offer restore/discard on project reopen. Core tests cover isolated recovery paths, round-trip, and clear; manual crash/reopen UI validation remains open.
- [ ] Define serialized transforms and resource ownership for each node family, and add crash-safe dirty-state recovery; interactive editor validation remains open.
- [x] Serialize Node3D position, scale, and quaternion rotation in schema-v1 string properties; runtime instantiation and Editor Inspector controls now cover Node3D, MeshInstance3D, Camera3D, and DirectionalLight3D. Runtime parser test covers TRS composition; model/resource-reference ownership and visual Editor validation remain open.
- [x] Serialize Camera3D field of view and clipping planes in scene v1; runtime validation, Editor Inspector controls, and camera-driven renderer tests cover perspective values. Orthographic projection and interactive Editor validation remain open.
- [x] Resolve file-loaded scene resources relative to the scene document's parent when no project resource root is supplied; preserve explicit project-root overrides. Host parser tests cover both paths.
- [x] Compose nested Node3D local transforms into a global transform, including rotation/non-uniform scale and detachment; runtime scene tests cover composition. Graphics backend consumption of the global transform remains open.
- [ ] Add Engine-side scene instantiation, resource ownership/lifecycle, and renderer-backed viewport preview after runtime contracts are defined.
- [ ] Validate create/save/reopen and malformed-scene diagnostics interactively; run schema and parser checks on the host.

This is a Proteus-owned document/editor workflow inspired by Godot's node and
scene concepts. It does not import or execute Godot scenes, include Godot code,
or waive the M10 Runtime and Workbench alpha gates.

## Workbench preview checkpoint (0.0.2)
- [x] Independent POSIX host core and CLI compiled.
- [x] External native CMake library configure/build/install through CLI verified.
- [x] Native runtime CTest passed.
- [ ] Verify Git clone/update and archive acquisition, SDK bootstrap recipes, real Wii U/PS3 builds.
- [ ] Persist projects, add independent port source profiles, package staging/ownership, cancellation, full compiler fingerprint and dependency solver.
- [ ] Validate target package discovery and ABI isolation with real SDKs.

## Current feature branch plan and evidence (2026-12-12)

Branch: `codex/m1-toolchain-build-audit`, based on pushed commit
`9de256f`. This slice closes two M1 dispatcher fixture gaps and adds an M2
external CMake pipeline integration check. Next work remains in dependency
isolation, build fingerprints/command preview, and portlib ownership; the checks
above do not close all of M1, M2, or M3.

- `toolchain_paths_and_idempotence`: a fake Wii U toolchain and workspace with
  spaces configure and build a static consumer; the dispatcher is included a
  second time; a missing toolchain fails with an explicit diagnostic. Target
  `find_library` and `find_package` sentinels resolve from the SDK portlib root
  while host-only sentinels are rejected. CTest passed on 2026-12-12.
- `external_cmake_pipeline`: a local project configures, builds, and installs
  without Proteus Engine or network fetching; a second local project fails at
  compilation and its compiler diagnostic is returned by the process runner.
  CTest passed on 2026-12-12.
- The Engine plus SDL2 game testbed configure/build/install workflow passed on
  Linux, Wii, Wii U, and PS3. Separate compiler/link/architecture probes passed
  for Wii, Wii U, and PS3. See [verification.md](docs/verification.md).


## v0.0.3 — SDL2 target backend and portlibs registry
- Use SDL2 for portable target lifecycle, window/rendering, input and audio; native graphics backends remain optional. The bridge now exposes a C event-polling API for keyboard, mouse, touch, GameController, and joystick events, plus semantic navigation/accept actions. Full input profiles and platform-specific behavior remain open. Backend availability and readiness are tracked separately per feature and SDK. Console presets enable it; bare builds can opt in with `-DPROTEUS_BUILD_SDL2=ON`. Do not inject SDL2 into unrelated projects.
- Keep host SDL2/ImGui separate. Prefer SDK/community SDL2 ports and preserve platform link dependencies and startup requirements.
- Install CMake Find modules alongside toolchains. Prefer upstream config packages, then target pkg-config metadata where supported, then rooted header/library lookup. Use CMake built-in FindZLIB, FindPNG, FindJPEG, FindFreetype and FindThreads instead of duplicating them.
- Track successful Workbench/CLI CMake installs per platform using install_manifest.txt; expose `proteus list-installed PLATFORM` and GUI Installed portlibs. Missing files are reported. Direct external installs are not automatically registered.
- [ ] Validate real SDL2 ports and static transitive dependencies on Wii U and PS3.
- [ ] Implement SDL2 window/rendering, input events, audio streaming and filesystem integration.
- [ ] Add staged installs, collision prevention, version/source fingerprints, dependency graph, adoption of external packages, uninstall and rollback. Current registry is inventory only, not transactional package ownership.
- [ ] Verify GUI build and hardware packaging. Godot export templates remain post-alpha.

## Workbench build repair (0.0.3a)
- [x] Separate GUI dependency targets and add build-stage gates.
- [x] Rebuild independent host CLI.

## v0.0.3b installation and devkitPro policy (supersedes older paths)
Host presets install to `$HOME/.local`. The manager keeps one sysroot per target platform at `$PROTEUS_WORKSPACE/platforms/<platform>` and uses it as the install prefix for libraries it compiles. Vendor SDK sysroots stay read-only. SDK paths precede Proteus paths. `PROTEUS_TARGET_ROOT` overrides the directory that contains `platforms/` for testing. devkitPro tab provides raw package listings, info, install, remove and full upgrade through dkp-pacman; GUI confirms before pkexec. CLI mutation commands are explicit and noninteractive. No SDK database duplication. Pending: structured package browser, transaction preview, real SDK and GUI verification, privilege policy validation, robust pkg-config isolation.

## v0.0.4 — official ImGui backends
Host GUI uses SDL2 for windowing/input and official Dear ImGui backends. SDLRenderer2 is the default; OpenGL3 remains optional. Raylib remains an optional Proteus Engine/game backend. Use `cmake --preset host-gui` or `cmake --preset host-gui-opengl`. Build with the matching build preset. The Workbench consumes the pinned native SDL2 2.32.0 bundle; SDLRenderer2's raw geometry API requires SDL 2.0.18 or newer. ImGui is pinned to `v1.91.9b-docking` for Editor panels; offline source overrides: FETCHCONTENT_SOURCE_DIR_IMGUI and FETCHCONTENT_SOURCE_DIR_SDL2. Host install prefix remains ~/.local; target root remains /opt/proteus.
- [ ] Compile and run both GUI renderer configurations with real dependencies.
- [ ] Validate GUI SDK and package manager operations.


## v0.0.4a — SDK discovery and project import

- Shared host discovery checks DEVKITPRO, DEVKITPPC, PS3DEV, PSL1GHT, NXDK, PSPDEV, VITASDK, OO_PS4_TOOLCHAIN and Android NDK variables. Explicit paths take precedence; candidate files must exist. Xbox uses the original Xbox nxdk wrapper, not Xbox 360.
- `proteus discover wiiu` reports detected paths; GUI Detect SDK rescans. Saved paths remain overrides.
- Project selection validates the root CMakeLists.txt (or an explicitly supplied CMakeLists.txt path), expands ~/ and keeps configuration/options separate. No recursive guessing of nested projects.
- Configure uses the installed Proteus.cmake, out-of-source build directory and target prefix. Both stdout and stderr are captured; GUI reports exit status.
- Verified native CLI build, synthetic SDK path discovery for Wii U/PS3/Xbox, native external configure/build, missing CMakeLists rejection and intentional configure failure output. GUI and real console SDKs remain unverified. Candidate toolchain locations are hints, not proof of SDK compatibility.


## v0.0.5 SDK catalog increment

- Built-in catalog and JSON reference recipes (JSON is not yet interpreted at runtime).
- CLI: `proteus sdk-list linux`, `proteus sdk-catalog-install wiiu`, `proteus sdk-verify xbox360-libxenon`, `proteus dkp-groups wiiu`, `proteus dkp-search wiiu --name sdl2`.
- devkitPro group installation requires existing dkp-pacman and pkexec. Other providers require manual upstream setup; existing custom Git/archive acquisition remains available. No automatic execution of downloaded build scripts.
- Xbox 360 profiles: `xbox360-libxenon`, `xbox360-xsdk`; separate portlib prefixes under `platforms/xbox360/`. These wrappers are experimental; SDL2 disabled in new presets pending ports.
- Pending: bootstrap installers, release asset selection, executable recipe engine, structured package browser, compiler/linker tests on real SDKs, GUI compilation.

## 0.0.6 increment
- [x] Catalog installation preview and shared dispatch
- [x] LibXenon pinned source build command sequence (not tested on real SDK)
- [x] Verified archive acquisition connected to catalog installation
- [ ] Automatic devkitPro bootstrap and release resolution
- [ ] Real compiler/linker smoke tests and transactional rollback
- [ ] Executable JSON recipes and remaining source providers

## v0.0.7 increment
- [x] Shared C/C++ compile/link SDK probe with isolated overlay
- [x] GitHub release metadata retrieval in CLI and GUI
- [ ] Host-aware asset selection, reviewed checksums and automatic bootstrap
- [ ] Executable recipes, provider-specific installers and rollback
- [ ] Console packaging and hardware validation
- [ ] Full graphical package browser

## v0.0.8
- [x] JSON-backed GitHub release resolver with Linux host architecture filtering and digest requirement.
- [x] Shared CLI/GUI preview and exact asset approval.
- [ ] Official devkitPro bootstrap, full executable recipes, provider-specific installers and rollback.
- [ ] Live release and console validation.

## v0.0.9 SDK testing preview
- [x] Executable source recipe engine and pinned revision validation.
- [x] Source recipe plans for nxdk, VitaSDK, LibXenon (actual builds unverified).
- [x] Debian local reviewed package bootstrap entry point (actual transaction unverified).
- [x] GUI repository package filtering and multi-selection; CLI multi-package operations (GUI uncompiled).
- [x] Native CLI build and C/C++ compile/link probe.
- [x] Add provider-specific SDK Manager package updates: selected VitaSDK `vdpm upgrade` and PSPDEV `psp-pacman -Syu --noconfirm`, each through an absolute argv path with the selected SDK root in its provider environment. Fake-updater fixtures verify commands/environment and reject missing managers. Release/toolchain upgrades remain side-by-side installs; no real SDK package databases were changed.
- [ ] Automatic devkitPro bootstrap download, remaining provider installers, non-GitHub release selection.
- [ ] Rollback/repair, structured installed/update comparison, dependency transaction previews, official portlibs detection.
- [ ] Real GUI builds, SDK installs, console cross-compilation and packaging.

## Publication audit (2026-12-11)

- [x] Build both Workbench renderers on Linux and run offscreen startup checks.
- [x] Install Proteus Engine and link a separate native consumer. Configure, build, and install an external CMake project through the CLI without runtime linkage.
- [x] Link SDL2 samples for Wii, Wii U, and PS3 using the installed SDKs.
- [ ] Verify interactive GUI workflows, console packaging, emulator behavior, and physical hardware.

## M21 — SDL2 geometry API and target capability parity

- [x] Add safe repository-relative patch-series metadata to the portlib catalog; retain the Wii/GameCube SDL2 2.32.10 OGC patch and record its archive/source hashes.
- [x] Compile patched SDL2 2.32.10 static libraries for Wii and GameCube and link independent C consumers that call `SDL_RenderGeometry`; installed SDKs remain untouched and no target execution is claimed.
- [x] Confirm the current PS3 SDK profile has SDL2 2.0.13 and the NXDK profile has SDL2 2.0.9; both predate `SDL_RenderGeometry` (upstream API floor 2.0.18).
- [x] Pin the PS3 PSL1GHT SDL2 source commit, patch the outdated `rsxInit` call for current PS3DEV headers, build/install the static baseline in the workspace, and link an independent window/renderer consumer as PPU ELF. This validates SDL 2.0.13 only; no target execution or geometry API.
- [x] Pin the NXDK SDL2 2.0.9 source commit; add a patch to redirect its Xbox makefile archive output into a workspace; build its native Xbox SDL source set and link an independent SDL window/renderer consumer as PE32 without modifying NXDK. No target execution or geometry API.
- [x] Pin the PS3 PSL1GHT and NXDK SDL2 source baselines and record source revisions and relevant toolchains before API patches.
- [x] Port upstream SDL2 2.0.18 to PS3 with a tracked PSL1GHT patch series. Its framebuffer renderer now queues flat and textured geometry through SDL's software triangle rasterizer; the static archive and independent textured-geometry consumer compile/link as PPU ELF. Pixel output and runtime behavior remain unverified on target.
- [x] Attempt to build upstream SDL2 2.0.18 for NXDK using its Xbox source drivers. The build reaches generic SDL sources but stops at Win32/NXDK API mismatches in thread/semaphore code; no archive or consumer link resulted. Existing SDL 2.0.9 remains the only verified NXDK SDL path.
- [x] Probe official SDL2 2.32.10 against PS3DEV/PSL1GHT. The old 2.0.18 PSL1GHT patch does not apply to the newer release (394/885 hunks fail); a clean CMake configure also stops because SDL has no selected PS3 thread backend. No PS3 2.32 archive was produced.
- [x] Port SDL2 2.32.10 to PS3/PSL1GHT with tracked patch `recipes/patches/sdl2-2.32.10-psl1ght.patch`. The patch applies cleanly to the official source archive, reproduces the built probe tree, compiles/installs the static SDL archive, and links an independent `SDL_RenderGeometry` consumer as big-endian PPU ELF. Target execution, pixel output, input/audio behavior, and Portlibs Manager staged builds remain unverified.
- [x] Add a follow-up PS3 SDL2 2.32.10 ABI patch for PSL1GHT audio and video bootstrap callback signatures. The ordered patch series applies to pristine SDL2; the affected driver objects compile without the earlier incompatible callback-pointer warnings, the refreshed static archive builds, and the independent PS3 geometry/audio consumer relinks. Audio and video operation on PS3 remain unverified.
- [x] Correct SDL2's PS3 integer scanner pointer types to use `Sint64`/`Uint64` consistently with the PPU ABI. The refreshed SDL string object builds without the prior incompatible-pointer warnings; the static archive and independent geometry/audio consumer relink. Arithmetic and parser runtime tests on PS3 remain unrun.
- [x] Build an experimental SDL2 2.32.10 NXDK patch using the existing Xbox framebuffer/XAudio backends and adapted NXDK SDL 2.0.9 thread/timer sources. The patch applies to pristine SDL source, compiles a static archive with Xbox video/audio selected, and links an independent consumer that opens audio, selects a software renderer, and calls SDL_RenderGeometry as PE32. No Xbox execution, audio output, or pixel output is claimed.
- [ ] Complete and validate SDL2 2.32.x on NXDK: joystick input, SDL companion libraries, audio playback, geometry pixels (texture/blend/clipping), packaging, and actual Xbox runtime remain unverified. Patch details and evidence are in `recipes/patches/README.md` and `docs/verification.md`.
- [x] Configure and compile SDL2 2.32.10 for Vita with `VITA=ON` and `VIDEO_VITA_PIB=ON`; apply a narrow tracked compatibility patch for the Vita mouse report fields missing from this SDK. Install into the probe prefix and link an independent C++ `SDL_RenderGeometry` consumer as a 32-bit ARM EABI5 ELF. No Vita package or target execution is claimed.
- [x] Identify PSPDEV's current SDK-native SDL2 candidate: package index lists SDL2 2.32.10-3 and PSPDEV v20261202 notes a fix for textured SDL_RenderGeometry. This is upstream availability only; PSPDEV is not installed locally and no Proteus PSP build is claimed.
- [ ] Install/select PSPDEV in a user-owned prefix and validate its SDL2 2.32.10-3 package with independent geometry, textured geometry, input, and audio consumers; test the output on PPSSPP or hardware. Do not maintain a Proteus fork unless the SDK package proves insufficient.
- [x] Add an isolated `psp-sdl2-probe` Engine configure/build preset that enables the existing SDL2/Proteus graphics consumer against PSPDEV packages. The preset is metadata-validated only because PSPDEV is not installed; no PSP compile/link is claimed.
- [x] Add and verify explicit staged-CMake-port promotion into the Proteus-managed platform prefix. It validates receipt paths, preflights destination collisions, guards the prefix with a lock, and records ownership. The native manager build and focused staging/promotion CTest passed; no console source rebuild or install is claimed.
- [x] Add ownership-based `port-uninstall` for Proteus-managed packages. It refuses shared-file removal or paths outside the managed prefix; the focused fixture verifies shared ownership is protected and package files/records are removed after protection is cleared.
- [x] Record SHA-256 digests for newly promoted files and refuse uninstall if an owned file changed. Known-answer tests cover empty, short, and multi-block inputs; the lifecycle fixture covers modification refusal and retry after restoring content.
- [ ] Bring SDL2 2.32.x to Xbox 360 separately for LibXenon and XSDK, or define a documented Proteus SDL2 compatibility adapter over a validated platform-native renderer. Validate compiler/linker, XEX packaging, SDL_RenderGeometry semantics, input, and audio on an emulator or physical console. The existing upstream SDL-xenon project is SDL3 and does not satisfy this SDL2 gate.
- [ ] Probe the alternative XSDK path: build XSDK SDL-xenon (SDL3) plus upstream sdl2-compat into a minimal title, following the external static-link/symbol-renaming report. Keep this separate from a native SDL2 2.32 port and from LibXenon; compile, link, inspect XEX imports, and test a textured geometry/audio/controller sample in an XSDK-capable emulator or on hardware.
- [ ] Build and validate one XSDK and one LibXenon sample independently, including the XSDK XEX path and the LibXenon ELF/XELL path. Keep each SDK's runtime, sysroot, graphics API, and package identity isolated; do not call Xbox 360 support complete from toolchain detection alone.
- [ ] Evaluate OXDK as an optional Unix-host adapter for user-supplied Xbox 360 XDK files after the generic Make adapter exists. Keep all proprietary payload discovery user-controlled; validate the adapter only with a lawfully supplied local SDK and never redistribute its contents.
- [x] Audit Xbox 360 workflows and document LibXenon, XSDK, OXDK, and RXDK-360 separately. Pin the `Wolf3s/SDL2x360` head and confirm its SDL header says 2.32.10; note its Visual Studio/Xbox 360 project model and RXDK-360 migration TODO. The repository has no root license and no Proteus build evidence. No source was imported or executed. See `docs/platforms/xbox360.md`.
- [x] Review the MIT-licensed RXDK-360 `xbox-360-port-enablers` reference at pinned commit `c541aae8ec1f475d8b38c5c73bd4961d679b2ae8`. Record its D3D9/tiled-upload, XAudio2, XInput, filesystem, shader, and title-lifecycle constraints. Its Windows-local build is not a Proteus recipe and was not run; hardware results remain upstream claims.
- [ ] Confirm SDL2x360 source provenance/license and exact revision with its maintainers, then compare its platform code and companion libraries against SDL2 2.32.10 before selecting a LibXenon or XDK/XDK-compatible port strategy.
- [x] Resolve the NXDK host-linker prerequisite without changing the installed SDK: find LLD 18.1.3 in the workspace's extracted `lld-18` package and LLD in Android NDK r30; link a minimal NXDK object to a PE32 executable using each through temporary `PATH`. Reconfigure SDL 2.32.10 with NDK LLD: compiler identification/linking succeeds and configuration reaches SDL, then fails because upstream SDL has no NXDK thread backend. An NXDK-specific source integration remains required.
- [x] Correct Xbox 360 XSDK discovery to distinguish SDK source root (`XSDK_ROOT`) from compiler prefix (`XSDK_TOOLCHAIN`), using upstream `powerpc-xsdk-elf-{gcc,g++}` names and a CMake fixture. Actual XSDK compile/link remains unavailable because it is not installed.
- [x] Add the reviewed XSDK source recipe pinned to upstream commit `9e6de98f6b5d737bce0fecd2864edae94bdd2637`; resolve bundled `<XSDK_ROOT>/toolchain` discovery while preserving explicit overrides; reject unsafe in-place `git pull` for source-built Xbox 360 SDKs. SDK discovery, update refusal, recipe planning, and both CMake dispatcher layouts pass local fixtures. The recipe has not been executed, and no XSDK or Xbox 360 artifact is claimed.
- [x] Recheck Xbox 360 SDK options and current PSP/Vita acquisition guidance. Catalog active `xenosworks/xsdk` separately from LibXenon and record upstream-only XEX/Xenos capabilities; confirm no local PSPDEV, LibXenon, or XSDK compiler and a legacy VitaSDK install. Proteus validation and managed bootstrap/update workflows remain open.
- [x] Run a read-only SDK Manager plan for the pinned XSDK recipe and review the exact build script at that commit. The plan resolves separate source and install prefixes; execution remains pending explicit approval, and no compiler is claimed.
- [x] Fix PSPDEV and VitaSDK acquisition planning: PSPDEV shows a manual, digest-verified release path instead of failing on a missing source SHA; VitaSDK pins the signed `vdpm` v0.1.6 bootstrap, resolves the 2026.08 channel, and displays the exact environment and commands. A CLI fixture verifies both plans stay read-only and that PSP source installation is rejected with usable guidance.
- [x] Add an offline PSP archive installer fixture using a fake downloader and a real tar archive. It verifies a bad SHA-256 is rejected before extraction, a matching archive is extracted into the managed SDK prefix, and a second install refuses to overwrite it. This validates installer mechanics only; PSPDEV release resolution, SDK verification, and PSP compilation remain untested.
- [x] Cover the GitHub release resolver with PSPDEV-style Ubuntu x86_64 and arm64 assets, checking it chooses the exact host asset and published digest from the newest stable release. This fixture does not download or validate a real release.
- [x] Extend PSPDEV release matching to macOS and add host fixtures for Linux x86_64, macOS arm64, and native Windows rejection with WSL guidance. This extends metadata selection only; no macOS SDK archive or WSL setup was downloaded or tested.
- [x] Backport the SDL_RenderGeometry API and software triangle queue into the pinned NXDK SDL 2.0.9 source. The static Xbox archive rebuilds in a workspace prefix, and an independent geometry consumer relinks as PE32. The renderer retains viewport state across separately flushed clip/viewport commands.
- [x] Add a host C++ pixel probe for flat/textured clipped triangles and clip reset through the patched SDL software renderer; dummy-video output passes. This does not exercise NXDK's display driver.
- [x] Extend the SDL2 portlib consumer to exercise Proteus C-facade capability query, SDL BMP decode, RGBA8 texture create/update, colored/textured indexed geometry, mesh lifecycle, present, and queued PCM. Linux SDL2 2.32.0 dummy drivers pass 10/10 checks; the consumer compiles/links for NXDK (SDL2 2.32.10), PS3 (PS3DEV PPU SDL2 2.32.10), Wii U (SDL2 2.32.10), and Vita (VitaSDK). These console artifacts were not executed and do not validate audio output or rendered pixels. SDL2_image formats such as PNG/JPEG remain separate dependencies.
- [x] Extend the SDL2 target consumer with joystick enumeration, poll, axis/button reads, and a zero-output rumble API reference. It compiles/links against patched PS3 SDL2 2.32.10 and NXDK SDL2 2.32.10 as PPU ELF and PE32; the link commands use PS3DEV and NDK LLD respectively. Neither executable was run; controller behavior and rumble remain unverified.
- [ ] Validate PS3 and Xbox target pixels, clipping, blend modes and texture sampling on emulator or hardware. The PS3 command/consumer path compiles and links, but console output remains unknown.
- [x] Add Linux SDL software-renderer pixel checks for indexed geometry, texture/vertex color modulation, texture plus vertex alpha blending, renderer clip rectangles, invalid geometry, and 3D homogeneous clipping. Dummy-driver pixel tests pass; these checks cover SDL's software renderer only.
- [ ] Add the same pixel conformance coverage for native GX/GX2/RSX and console SDL2 ports, including blend/clip state, invalid inputs, texture orientation, and software fallback equivalence where readback is available. Run target binaries on emulator or hardware; console compile/link alone does not pass this gate.
- [ ] Inventory optional SDL2_net, image, mixer, TTF, sensor, camera, and controller-output dependencies per SDK; register only source or SDK packages with verified provenance, license, and compile/link evidence.
- [ ] Unify common input/audio/display/network calls while exposing touch, motion/IR, GamePad display/audio, camera, phone sensors, and controller speakers as capability-queried extensions. Report unsupported operations explicitly; do not emulate physical device capabilities with silent no-ops.
- [ ] Verify geometry, input, audio and optional device features on emulators or hardware independently of source compile/link checks.

- [x] Verify local PS3DEV SPU compiler/linker and PPU `embedspu` pipeline with an isolated probe: SPU ELF built, embedded into a PPU object, and PPU relocatable link passed. This is compile/link evidence only; SPU launch, DMA, synchronization, performance and hardware execution remain open. See `docs/platforms/ps3.md` and `docs/verification.md`.

- [x] Add a platform media/rendering compatibility chart that separates compile/link evidence from runtime testing.

Reference: [SDL2 geometry API compatibility](docs/compatibility/graphics.md) and [patch series policy](recipes/patches/README.md).

See [verification notes](docs/verification.md) for the commands and scope of these checks. The runtime and Workbench alpha gates remain open.
- [x] Remove C++ RTTI dependencies from built-in scene node dispatch, `Variant` value access, and exact-type `Node::get_component<T>()` lookup; native scene component lifecycle test passes and NXDK component, scene JSON, Variant, and SDL threading probes link as PE32/COFF. No Xbox execution is claimed. Queries for custom component base classes beyond `Component` still need explicit no-RTTI type relationship metadata; see `docs/verification.md`.

## v0.0.10 — NodeUI input and sample media (2026-12-20)

- [x] Add the initial `LineEdit` vertical slice: scene JSON properties, pointer focus, UTF-8 append/backspace, character limit, submit/text-change callbacks, SDL text input, and a visible cursor when TTF is present. Linux CTest covers scene input and JSON; Linux sample scene rendering and Android arm64 sample linking exercise the integration.
- [x] Expand the Simple Sample with an original transparent 4×4 player/coin atlas, PCM music and jump cues, a second DejaVu font variant, and a menu player-name field. Linux dummy SDL video/audio smoke passes; Android arm64 compiles the sample as `libmain.so`.
- [ ] Complete NodeUI layout and authoring: typed serializable signals, NodePath connections, focus traversal for text controls, ItemList/tab/container/FileDialog nodes, editing controls in the Inspector, and visual parity between Editor and target renderer.
- [ ] Make the Editor viewport use Proteus Engine and NodeUI, then rebuild the Editor inside that editor. Current host Workbench remains a separate GUI; the viewport is still an authoring preview.
- [ ] Finish clean Engine and Simple Sample build/link coverage for every installed SDK, resolve optional dependency gaps, package Android APKs, and run target artifacts in emulators/hardware. SDK discovery or archive creation does not satisfy this gate.

## v0.0.11 — Cross-target scene JSON dependency (2026-12-21)

- [x] Enable runtime scene JSON by default. Prefer the selected target's JsonCpp package; when absent, CMake fetches the pinned JsonCpp 1.9.6 commit into the Engine build `_deps` directory. Preserve an offline `PROTEUS_JSONCPP_SOURCE_DIR` override and the SDK-specific PS3 compatibility compile.
- [x] Change the Simple Sample JSON probe to call Proteus `load_scene_json_file` through the installed `proteus-scene-json` target; remove the second JsonCpp build from the sample. Stage the scene document beside the sample assets and resolve resource paths from the project root.
- [x] Rebuild the Linux Engine and pass all 38 Engine CTests, including runtime JSON loading. Linux menu and platformer smoke runs load `assets/scenes/main.scene.json`, the logo and font, and start WAV playback using dummy SDL drivers.
- [x] Reconfigure GameCube, Wii, and Wii U Engine/sample profiles to prefer their installed devkitPro JsonCpp package, then compile/link each sample with the shared scene loader enabled. The outputs are big-endian PowerPC ELF32 and were not run.
- [x] Compile and link Android NDK r30 Engine/sample with scene JSON enabled as AArch64 `libmain.so`, and PS3DEV PPU GCC 7.2.0 Engine/sample with scene JSON enabled as a static PPU ELF. The PS3 profile used the cached pinned source as an offline source override; neither target was run.
- [x] Rebuild the Proteus CLI and GUI and pass all 30 Workbench CTests after the JsonCpp and sample integration changes.
- [ ] Validate Android APK asset packaging and parse the sample scene on Android/PS3 runtime or emulator. Continue full UI authoring, Editor viewport, and per-SDK runtime coverage.

## v0.0.12 — Keyboard focus traversal for LineEdit (2026-12-21)

- [x] Add display-scoped `SceneTree::focus_next_text_control` traversal. It skips hidden, disabled, and non-editable LineEdit nodes, wraps forward/backward, and clears button focus on the active display when text focus changes.
- [x] Route SDL `Tab` and `Shift+Tab` into the shared SceneTree focus API and update SDL text-input activation when focus moves.
- [x] Add host tests for first focus, traversal past hidden/disabled controls, forward/backward wrap, and Wii U GamePad display scoping. Console behavior remains limited to platform event adapters that call the shared API; target keyboard behavior and hardware execution are unverified.
- [ ] Continue full NodeUI authoring: typed serializable signals/NodePath, cursor selection and editing, general focus navigation across all Controls, layout containers, ItemList, tab containers, FileDialog, Inspector authoring, and an Engine-backed Editor viewport.

## v0.0.13 — Unified Button and LineEdit focus (2026-12-21)

- [x] Extend SceneTree keyboard/controller navigation to a shared tree-order chain of enabled Buttons and editable LineEdits, with wraparound and per-display focus. Accept activates the focused Button or submits the focused LineEdit.
- [x] Synchronize pointer-selected Buttons with keyboard focus; ignore hidden or disabled ancestors and preserve Wii U GamePad viewport isolation.
- [x] Add C++ tests for mixed Button/LineEdit navigation, pointer focus, accept actions, and SDL Tab/Shift+Tab traversal. A clean Linux Engine build compiled the UI and SceneTree targets; all 38 Engine CTests passed when the loopback test was rerun outside the restricted sandbox. The first clean build required `PROTEUS_ENGINE_ENABLE_GLTF=OFF` because the network-restricted environment could not fetch cgltf. The existing Engine preset also had a stale Box2D source path and could not configure as-is.
- [ ] Continue full NodeUI authoring: typed serializable signals/NodePath, cursor selection and editing, navigation across the remaining Control types, layout containers, ItemList, tabs, FileDialog, complete Inspector authoring, and an Engine-backed Editor viewport that can support self-hosting.

## v0.0.14 — Deterministic Engine baseline preset (2026-12-21)

- [x] Pin optional Box2D and Bullet adapters off in the baseline Engine presets. A stale local Box2D override can no longer break routine profile reconfiguration when physics is not requested.
- [x] Reconfigure the existing Linux Engine preset successfully despite its stale Box2D path. This confirms configure only; it does not rebuild the preset profile or test optional physics. The fresh v0.0.13 Engine build and 38/38 CTest evidence remains in the preceding entry.

## v0.0.15 — LineEdit caret, selection, and deletion (2026-12-21)

- [x] Add UTF-8 code-point cursor movement, Home/End, Shift+Arrow selection, select-all, selection replacement, Backspace, and forward Delete to LineEdit and SDL keyboard handling.
- [x] Draw a caret at the current text position and a highlight behind selected text through the SDL2 UI renderer.
- [x] Linux SceneTree and SDL UI tests pass, and the full Engine suite passes 38/38 across the sandbox run and the permitted local-loopback test. Engine SceneTree/SDL UI targets compile/link for Android arm64, GameCube, Wii, Wii U/GX2, and PS3/RSX. The existing Xbox/NXDK profile cannot configure because `nxdk-link` cannot find host `lld`. No target runtime was run.
- [ ] Add pointer-position caret placement, IME composition support, clipboard integration, and horizontal scrolling for long LineEdit values. Continue NodePath/signals, containers, ItemList, tabs, FileDialog, Inspector authoring, and the self-hosted Editor viewport.

## v0.0.16 — Typed UI signals and NodePath lookup (2026-12-21)

- [x] Replace single-callback Button and LineEdit fields with a typed signal primitive supporting multiple connections, connection IDs, disconnect, and snapshot emission while preserving lambda assignment.
- [x] Add `Node::get_node` and `SceneTree::get_node` lookup for relative child paths, `.`/`..`, and absolute paths from the scene root.
- [x] Test signal snapshot/disconnect behavior and relative, parent-relative, absolute, and missing node paths. Linux focused UI tests pass; the full 38-test suite passes when the loopback test is rerun with socket permission. Android, GameCube, Wii, Wii U/GX2, and PS3/RSX Engine UI libraries compile/link.
- [ ] Scene JSON connection serialization and validated dispatch landed in v0.0.17; Editor authoring landed in v0.0.18. Add script method binding; the Inspector connection workflow is tracked in v0.0.18.

## v0.0.17 — Serialized NodeUI signal connections (2026-12-21)

- [x] Extend scene JSON with validated source signal, target NodePath, and method records for Button `pressed` and LineEdit `text_changed`/`text_submitted`; reject malformed or unsupported connections.
- [x] Add SceneTree named C++ method binding and connection dispatch. Tests load and invoke Button and LineEdit connections, and the Simple Sample exercises Start, Exit, and player-name submission through the serialized scene path.
- [x] Host scene documents preserve connections through save/load and remove links whose nodes are filtered out for a target platform. The `project_manifest` test passes.
- [x] Linux Engine builds and all 38 CTests pass when the sandbox-restricted loopback test is rerun with socket permission. The Linux Simple Sample builds against the freshly installed Engine and its dummy-driver menu loads scene JSON and starts WAV audio. Android, Wii U, and PS3 scene JSON targets compile/link; prior v0.0.16 checks cover GameCube/Wii UI libraries. No target runtime or Android APK package is verified.
- [ ] Add script method registration, FileDialog, remaining Godot-like Control nodes, and the self-hosted Editor viewport. The Inspector supports serialized C++ method connections; script methods are not available.


## v0.0.18 — Editor signal connection authoring (2026-12-21)

- [x] Add a Signals section to the Node Inspector for Button and LineEdit nodes. It selects the supported signal, chooses a target node by scene path, suggests an `on_<node>_<signal>` C++ method, and supports method editing and connection removal.
- [x] Keep connection paths valid when connected subtrees are renamed, indented, or outdented; removing a subtree also removes its incoming and outgoing connections. Project model tests cover path rewrites through reparenting and rename-prefix updates.
- [x] Build and link the Proteus GUI target. The focused `project_manifest` test passes. Full Workbench CTest passes 29/30; the nested Engine suite passes 39/40, with only loopback socket creation blocked by the sandbox. The requested elevated rerun could not be reviewed before its deadline, so this run has no fresh privileged socket result.
- [ ] Add script method registration, runtime/editor connection target validation, keyboard-driven node selection, full Control authoring, FileDialog, and Engine-backed self-hosting.

## v0.0.19 — CheckBox NodeUI vertical slice (2026-12-21)

- [x] Add CheckBox as a Button-derived control with serialized checked state, `toggled(bool)`, pointer/controller activation, and named C++ signal dispatch.
- [x] Draw CheckBox geometry in the SDL2, GX2, and RSX UI adapters. Add Inspector authoring for label text, initial checked state, and `pressed`/`toggled` signal connections.
- [x] Linux Engine focused tests pass for pointer/controller toggle behavior, signal emission, JSON state loading, and bound callback dispatch. The GUI builds and links.
- [x] Android arm64 scene JSON, SDL2 UI, Engine, and Simple Sample `libmain.so` compile/link with NDK r30 and the shared-SDL APK workspace. Wii U scene JSON, GX2 UI, Engine, and Simple Sample ELF compile/link; PS3 scene JSON, RSX UI, Engine, and Simple Sample ELF compile/link with the selected PPU SDK.
- [x] Add a Music enabled CheckBox to the Simple Sample scene, bind `toggled(bool)` to stop/restart the sample music, and pass a Linux dummy-driver scene/menu smoke run with WAV startup.
- [x] Revalidate PS3 text support using the existing Proteus-owned SDL2_ttf 2.24.0 overlay and cached JsonCpp source: current Engine TTF/RSX/scene targets and the Simple Sample PPU ELF build/link; `readelf` confirms SDL_ttf and FreeType symbols are present.
- [x] Update the Editor scene preview to distinguish CheckBox controls and show their serialized checked state and label.
- [ ] Validate CheckBox appearance on Android and console renderers, package/run the Android APK, and continue ItemList, tabs, containers, FileDialog, and the Engine-backed Editor viewport.

## v0.0.20 — platform rebuild and exact-package sample checks (2026-12-21)

- [x] Bump Manager and Engine project versions to 0.0.20.
- [x] Rebuild the Engine with the current worktree for Linux, Android arm64, GameCube, Wii, Wii U, PS3, Switch, and 3DS.
- [x] Configure and compile/link the Simple Sample against the exact freshly staged Engine package for Linux, Android arm64, GameCube, Wii, Wii U, PS3, and Switch. Run the Linux sample with dummy SDL video/audio drivers and verify scene, image, and WAV startup paths.
- [x] Run native Engine tests (41/41 excluding the sandbox-restricted loopback socket test) and Workbench tests (29/29 excluding the nested Engine test launcher; nested Engine configure/build pass independently).
- [ ] Add or validate the SDL2 runtime/backend for 3DS; its current Engine package cannot build the SDL2-based Simple Sample.
- [ ] Resolve PSPDEV compiler host ISA compatibility, restore/discover the active VitaSDK root, and provide NXDK with a compatible `lld`; retry Engine and sample builds after those toolchains are available.
- [ ] Package and run the Android APK after Gradle and API 35 are available; validate on emulator/device. Do not mark APK export complete from `libmain.so` link evidence.
- [ ] Complete NodeUI layout and authoring: containers, tabs, ItemList, FileDialog, theme resources, editing controls, and a viewport rendered by Proteus Engine. The current NodeUI is a useful subset, not a complete Godot Control system.

## v0.0.21 — tabbed NodeUI and reusable Project Library (2026-12-21)

- [x] Add `TabContainer` to runtime scene types and JSON. Direct children are pages; only the selected page processes, renders, accepts pointer input, and participates in keyboard focus. Clicking a tab-header segment changes pages and clears stale hidden-page focus.
- [x] Draw selected tab header segments in SDL2, GX2, and RSX UI backends. Add the current tab and header height to the Workbench Inspector and show the active page in the editor preview.
- [x] Add tests for selected-page focus/input, JSON settings, invalid page indexes, and display routing. Linux `scene_input_dispatch`, `scene_json_runtime_load`, and `scene_display_ui_routing` pass.
- [x] Reconfigure and compile the Wii U Engine including GX2 UI and the PS3 Engine including RSX UI with the current SDK presets.
- [x] Add reusable `Proteus::project-library` host service: scan direct child project folders, ignore hidden folders, validate `proteus.project`, retain invalid entries with diagnostics, sort names, and persist the selected library root. Default location is `~/dev/ProteusProjects`.
- [x] Add the current Workbench Project Library window and extract the scene viewport preview into its own ImGui-specific source module. The Project Library service has no ImGui or SDL dependency and is installed separately from the Workbench executable.
- [x] Add the first monochrome white PNG/SVG icon set for project, scene, node, control, texture, audio, video, mesh, camera, and settings.
- [ ] Make the Project Library a standalone first screen backed by an installed relocatable `ProteusManager` package. SDK Manager and Godot-style Editor remain later applications built on reusable host libraries.
- [ ] Split the 2,200-line Workbench screen into functional UI modules beyond the scene preview; keep those modules ImGui-specific until the new Project Manager GUI is working.
- [ ] Add a project component manifest and per-project link plan so unused image/audio/video/physics/3D dependencies are excluded. Existing Engine modules are separate CMake targets, but several UI translation units still pull their optional media dependencies together.
- [ ] Add optional SVG rasterization for runtime projects and validate it on console SDKs. The current SVG files are source assets only; console-safe SVG decoding is not yet implemented. PNG icons are the fallback.
- [ ] Continue NodeUI: layout containers, FileDialog, theme resources, and an Engine-backed Editor viewport. ItemList authoring/rendering and TabContainer page labels/focus/navigation now have runtime and Workbench slices; NodeUI and the Workbench preview remain incomplete.

## v0.0.22 — Engine-backed Project Manager and installation architecture (2026-12-21)

- [x] Add an optional native `proteus-project-manager` Proteus Project target,
  backed by the Engine NodeUI SDL2 renderer and the project-library service.
  Its scene document defines the main library/details/status areas; runtime code
  adds project entries, metadata, target selection, and build actions.
- [x] Add a finite `--frames` mode and a dummy-driver CTest smoke entry so the
  standalone Project Manager can be exercised without leaving a window open.
- [x] Document the proposed `/opt/proteus` system layout, configurable SDK
  root, user-writable state/cache paths, read-only vendor SDK boundary, and
  staged migration. `/opt` installation and SDK acquisition are not performed
  by this change.
- [x] Record Android Project Manager/Editor direction: share portable project
  and NodeUI code, omit SDK Manager and host build services, and require APK
  packaging plus emulator/device evidence before claiming Android app support.
- [x] Build the complete native preset, pass the Project Manager dummy-driver
  CTest, stage-install the Manager and Project Manager under the build tree,
  launch the installed app for four frames, and compile/run an independent
  consumer against the installed `Proteus::project-library` package (with its
  pinned host dependency prefix supplied).
- [ ] Separate project document/model APIs from `proteus-core` host services
  before attempting Android frontend compilation; current Project Manager
  remains host-only.
- [x] Create and switch to the local versioned `dev-v0.0.22-alpha` feature
  branch. Remote push and branch pruning are still pending; no remote branch
  or pruning is claimed.

## v0.0.23 — ScrollBox and Inspector authoring (2026-12-21)

- [x] Add ScrollBox as a runtime NodeUI type with independently enabled scroll
  axes, clamped offsets, wheel step, `scrolled` signal, clipped hit testing,
  and automatic SDL2 scrollbar drawing.
- [x] Load ScrollBox settings from scene JSON and accept ScrollBox as a scene
  root. Tests cover axis settings, content bounds, offset clamping, clipped
  pointer input, wheel scrolling, and signal emission.
- [x] Add ScrollBox settings and `tab_changed`/`scrolled` signal options to the
  existing Inspector. Expose common visibility/enabled properties, Label text
  and wrapping, TextureRect filter, and MeshInstance3D resource selection.
- [x] Remove Sprite2D from the node picker until its runtime renderer exists,
  while preserving it in the host project document model so legacy scenes are
  not rejected during migration. TextureRect remains the supported image node.
- [x] Document the current Inspector surface and the UI consolidation plan in
  `docs/ui-node-inspector.md`.
- [x] Add a wide mascot-based boot-splash artwork concept and disclose its AI
  assistance. Runtime display and executable icon embedding remain unclaimed.
- [x] Extract the Inspector into `scene_inspector.cpp`, then build and link the
  v0.0.23 Workbench GUI. Rebuild and pass `project_manifest` after restoring
  legacy Sprite2D document compatibility.
- [ ] Add schema-driven property descriptors, undoable Inspector edits, and
  equivalent GX2/RSX text wrapping.
- [ ] Rebuild the Project Manager around the shared charcoal/red UI system,
  expose SDK Manager as a separate manager page/window, and make opening a
  project transfer control to the Editor and close the Manager.
- [x] Repair the Project Manager library screen's anonymous namespace and
  classify ScrollBox/GamePad viewport nodes as UI requirements. Build the
  `proteus-project-manager` target against the freshly installed Linux Engine;
  `project_manager_ui_smoke` and `project_manifest` pass 2/2.

### Follow-up progress (2026-12-22)

- [x] Add shared ScrollBox scrollbar thumb dragging and keyboard directional
  scrolling after wheel/thumb interaction. Linux scene input, Wii U display
  routing, and SDL display routing tests pass; no hardware input claim.
- [x] Bring GX2 and RSX ScrollBox rendering closer to SDL2 with child offsets,
  inherited nested scissor clipping, and vertical/horizontal scrollbar drawing.
  Wii U GX2 and PS3 RSX UI targets compile/link, and independent consumers link
  against fresh installed Engine packages. GameCube/Wii GX UI and shared scene
  targets are up to date. Target pixels and console input remain untested.
- [ ] Complete backend parity for text wrapping, the remaining Control widgets,
  and runtime pixel verification on available emulators/hardware.

## v0.0.29 — TabContainer keyboard/controller navigation (2026-12-22)

- [x] Give a clicked TabContainer keyboard/controller focus. LEFT/RIGHT actions switch pages with wraparound and emit `tab_changed`; focus traversal to another control clears tab focus.
- [x] Verify Linux scene input/display/JSON tests (4/4) and compile/link the shared scene target with GameCube, Wii, Wii U, and PS3 SDK profiles. Runtime behavior on console remains unverified.
- [ ] Continue container layout, FileDialog, theme resources, and Engine-backed Editor viewport work.

## v0.0.30 — TabContainer visual navigation feedback (2026-12-22)

- [x] Expose TabContainer navigation focus as non-serialized runtime state. Header clicks set focus; pointer activity or tabbing to another control clears it.
- [x] Render page names on SDL2, GX, GX2, and RSX when a font is configured. Indicate focus with theme text outline on SDL2 and a brighter theme accent on the console adapters.
- [x] Verify title and focus pixels through the Linux SDL2 software renderer, pass the Linux Engine CTest suite (41/41), and compile/link GX for GameCube/Wii, GX2 for Wii U, and RSX for PS3. Console visual behavior remains unverified.
- [ ] Continue layout containers, FileDialog, reusable theme assets, and the Engine-backed Editor viewport.

## v0.0.31 — HBoxContainer and VBoxContainer (2026-12-22)

- [x] Add horizontal and vertical NodeUI layout containers. They place visible direct NodeUI children in scene order, respect custom minimum sizes, apply configurable padding/separation, and optionally fill the cross axis without mutating authored child properties.
- [x] Load layout settings from scene JSON, expose both types and controls in the Workbench Inspector, and draw their arranged children in the ImGui scene preview.
- [x] Test row/column geometry, invalid settings, pointer hit routing, and SDL2 child pixels on Linux; pass project manifest and GUI builds. GameCube/Wii GX, Wii U GX2, and PS3 RSX plus scene JSON targets compile/link. No console runtime test.
- [x] Add main-axis expansion flags, nested minimum-size propagation, and main/cross alignment modes; Linux scene tests and available console compile/link probes are recorded under v0.32.
- [ ] Continue FileDialog and the Engine-backed Editor viewport.

## v0.0.32 — NodeUI box sizing and alignment (2026-12-22)

- [x] Add horizontal/vertical per-child expansion, nested BoxContainer minimum propagation, and begin/center/end/space-between plus fill/begin/center/end alignment.
- [x] Expose sizing and alignment in the Inspector and mirror the layout in the ImGui authoring preview. Preserve legacy `fill_cross_axis` scene data.
- [x] Verify the Linux Engine and Workbench builds plus GameCube/Wii GX, Wii U GX2, PS3 RSX, and Android scene JSON compile/link; record results and the loopback sandbox limitation in `docs/verification.md`.

## v0.0.33 — Project-rooted resource browser (2026-12-22)

- [x] Add a reusable host project resource listing API with case-insensitive extension filters, folder-first alphabetical order, hidden-entry exclusion, and symlink exclusion.
- [x] Route the Inspector's image, glTF/GLB, audio, and video pickers through the project-rooted browser. Reject navigation above the project root and store only project-relative paths.
- [x] Verify resource filtering, ordering, hidden files, and path traversal with `project_manifest`; build the GUI. The picker remains an ImGui Workbench tool; a portable runtime `FileDialog` Node and Engine viewport remain open.

## v0.0.34 — Engine-rendered Project Editor viewport (2026-12-22)

- [x] Transition from the standalone Project Manager to an Engine-rendered
  Project Editor in the same application window. Keep `--editor` for direct
  startup and `--open` for exercising the Manager handoff.
- [x] Load the metadata-selected project scene and render supported 2D NodeUI
  content through `Sdl2UiRenderer`; connect Button and LineEdit signals to the
  Editor output/status area.
- [x] Populate the first Project Files panel from the shared project-rooted
  resource listing service instead of a sample-specific hard-coded file list.
- [ ] Replace the static Inspector with node selection and editable,
  schema-driven properties; add expandable file navigation and scene save.
- [ ] Add 3D preview, target selection, and output/build state presentation.
- [ ] Validate the Engine-rendered viewport interactively on a desktop display.
  Dummy-driver tests verify execution and render success, not visual layout.

## v0.0.35 — Runtime Scene Tree selection (2026-12-22)

- [x] Build a hierarchical NodeUI Scene Tree from the loaded project runtime
  scene, including non-visual resource and 3D nodes so they remain selectable.
- [x] Connect the Engine `ItemList` selection signal to Inspector information
  for node name/type, UI position and size, and image/model/audio/video path.
- [x] Rebuild the native Engine package and clean-rebuild the Project Manager
  against its installed headers/libraries; Manager and Editor handoff CTests
  pass with the Engine-rendered Scene Tree and Inspector. A synthetic SDL
  pointer event selects `PlayerName` in the sample and the Editor test verifies
  the selected node identity.
- [ ] Add property descriptors, editable controls, validation and undo/redo;
  persist scene edits without dropping unknown data or unsupported node types.
- [ ] Verify pointer selection and the resulting Inspector layout interactively
  on a desktop display. Dummy-driver tests do not verify visual interaction.

## v0.0.36 — Editable and persistent NodeUI geometry (2026-12-22)

- [x] Add Inspector position and size LineEdit controls for selected NodeUI
  nodes, with finite-value/range validation and an Apply & Save action.
- [x] Update the live runtime node and save the scene via the existing
  validated, temporary-file-and-rename document path. Keep signal connections,
  node IDs, and unrelated serialized properties intact.
- [x] Test pointer selection, LineEdit text replacement, Apply & Save, disk
  reload, and malformed-input rejection against a temporary copy of the Simple
  Sample. Focused Project Manager/Editor tests pass.
- [ ] Confirm geometry editing and persistence visually on a desktop display.

## v0.0.37 — Inspector property schema and persistent undo/redo (2026-12-22)

- [x] Define descriptors for NodeUI position and size and generate their
  Inspector labels/LineEdit fields from the descriptors.
- [x] Add bounded undo/redo controls. Candidate documents are saved before the
  runtime geometry or history cursor changes; failed saves leave both intact.
- [x] Exercise malformed-input rejection and click Undo/Redo through SDL input.
  Reload the saved document at each step and verify the runtime Editor renders.
- [ ] Expand descriptors and controls across the rest of the NodeUI and scene
  types; add a dirty state and group related property changes.
- [ ] Confirm geometry editing and undo/redo visually on a desktop display.

## v0.0.38 — Inspector content and resource properties (2026-12-22)

- [x] Add Inspector descriptors and editable controls for Button/Label text,
  CheckBox state, Label wrapping, and LineEdit text, placeholder, and editable
  state. Keep values synchronized between the loaded runtime scene and the
  serialized scene document.
- [x] Add project-relative TextureRect, MeshInstance3D, AudioStreamPlayer, and
  VideoStreamPlayer resource fields. Reject absolute paths, parent traversal,
  non-files, and symlink escapes outside the project root; allow an empty path
  to clear a resource.
- [x] Apply property changes through the existing atomic scene save and
  bounded undo/redo history. The integration test exercises text, Boolean,
  geometry, resource path validation, disk reload, and undo/redo through SDL
  events against a temporary Simple Sample copy.
- [ ] Expand the schema to remaining node properties and expose defaults,
  validation hints, resource browsing, and dirty-state feedback.
- [ ] Verify layout and editing visually on desktop; test renderer/resource
  behavior on target hardware separately.

## v0.0.39 — Control layout and state Inspector (2026-12-22)

- [x] Expose NodeUI position, size, anchors, pixel offsets, custom minimum
  size, enabled state, and horizontal/vertical expansion, plus inherited Node
  visibility. Add CheckBox caption/state and LineEdit maximum character length.
- [x] Validate normalized anchors in [0,1], bounded pixel offsets, nonnegative
  size/minimum dimensions, and bounded whole-number maximum length. Persist
  edits through scene history and synchronize runtime nodes on Undo/Redo.
- [x] Reflow Inspector rows for smaller window heights and hide lower-priority
  explanatory text when space is tight. Test Control fields, invalid anchor
  rejection, CheckBox caption/state, LineEdit length, and Editor renders after
  resizing between 1280x820 and 1280x720.
- [ ] Add scrollable Inspector groups, typed field metadata, inline error
  feedback, and visual validation at additional resolutions.

## v0.0.40 — Scrollable Inspector and field validation (2026-12-22)

- [x] Move generated Inspector fields into the Engine `ScrollBox`; allocate
  rows to match the selected node schema instead of truncating at a fixed field
  count. Keep Apply/Undo/Redo controls outside the scrolling property area.
- [x] Show validation errors beside the affected property, expand that row,
  reveal it in the scroll viewport, and clear its error as the user corrects
  the value. Preserve the document and history when a value is invalid.
- [x] Keep the scroll viewport responsive to window-height changes and verify
  that field editing, validation rejection, scene save, undo/redo, and render
  execution continue to work.
- [ ] Verify scrollbar wheel/thumb interaction and error presentation visually
  on desktop at multiple resolutions; add screenshots or pixel assertions.

## v0.0.41 — Engine Editor theme override editing (2026-12-22)

- [x] Reuse the existing serialized NodeUI `theme_override`, color, and spacing
  token schema in the Engine-rendered Project Editor. Expose six RGBA colors,
  border width, padding, and button padding when a node has an override.
- [x] Validate color channels in [0,1] and spacing values in [0,256]. Enabling
  an override initializes a default Theme and restores any saved token values;
  save/Undo/Redo synchronizes theme state with the runtime NodeUI.
- [x] Exercise override enablement, scrolled color and spacing edits, disk
  persistence, and Undo/Redo through synthetic SDL mouse-wheel and text input.
- [ ] Add color picker controls and a reusable Theme resource editor; verify
  actual themed pixels across SDL2, GX, GX2, and RSX backends.

## v0.0.42 — SDL2 LineEdit clipping and Editor visual capture (2026-12-22)

- [x] Clip LineEdit text, selection, and caret to the control while retaining
  an ancestor ScrollBox clip. Long inspector values no longer paint over the
  scrollbar or adjacent UI.
- [x] Add an opt-in BMP capture to the Engine Editor interaction test through
  `PROTEUS_EDITOR_TEST_SCREENSHOT`; inspect the rendered 1280x820 result and
  shorten theme field labels to fit the Inspector column.
- [x] Build the native Engine with optional glTF disabled when the pinned
  cgltf source cannot be fetched, install it into a temporary workspace, and
  pass the Engine suite. The sandbox cannot create loopback sockets, so the
  network test reports skipped; other Engine tests pass.
- [x] Add horizontal cursor scrolling for long LineEdit values and verify the
  end of a long value stays visible after moving the caret to End.
- [ ] Capture desktop and alternate-resolution screenshots in CI when a
  display backend is available.

## v0.0.43 — LineEdit horizontal caret scrolling (2026-12-22)

- [x] Derive horizontal text offset from the focused LineEdit caret, crop the
  cached SDL text texture, and apply the same offset to selection and caret.
- [x] Keep text, selection, and caret inside the field and its ancestor
  ScrollBox clip; verify a long Inspector color value remains visible at the
  right edge after pressing End.
- [ ] Add mouse-drag selection, IME, and Unicode caret/scroll pixel tests; run
  pixel parity checks on GX, GX2, and RSX.

## v0.0.44 — Console LineEdit renderer slice (2026-12-22)

- [x] Add a UTF-8 font measurement API backed by SDL_ttf so target renderers
  can position the caret and selection without rasterizing a second temporary
  text image for each measurement.
- [x] Add clipped LineEdit backgrounds, focus borders, placeholders, selection,
  and caret-following horizontal text offsets to GX, GX2, and RSX UI renderers;
  add focused long-field link probes for those backends.
- [x] Build/link focused GX LineEdit probes for GameCube and Wii, the GX2 probe
  for Wii U, and the RSX probe for PS3. Build SDL2 2.32.10 and SDL2_ttf 2.24.0
  into ignored PS3 workspace prefixes, then link the Engine's TTF adapter and
  SDL geometry consumer against that pair. Two native UTF-8/TTF/fallback tests
  pass. No target pixels or physical console output are claimed by probes.

## M22 — Proteus Companion and Debugger (planned)

- [x] Add a versioned, bounded JSON identity/log/performance codec and TCP
  session APIs. Protocol v2 removes the pairing secret from HELLO, authenticates
  a fresh nonce challenge and WELCOME with HMAC-SHA256, and authenticates
  telemetry frames. Linux RFC-vector, schema, and loopback tests pass; traffic
  is still unencrypted and the service remains a sample, not a usable viewer.
- [x] Add a Wii libogc/lwIP TCP transport and compile/link the network and
  debug-protocol probes against the current devkitPro Wii SDK. This remains
  compile/link evidence; no target session was run.
- [x] Enforce a 120 telemetry-message/second per-session limit and test that
  the next authenticated frame closes with an explicit rate-limited result.
  Timeout behavior and redaction remain open before exposing the authenticated
  but unencrypted protocol on a LAN.
- [x] Add an installable Linux `proteus-debug-simulator` that performs the
  v2 handshake and sends a synthetic log/performance sample. Build and run the
  installed simulator against the installed loopback debug server; this is a
  protocol fixture, not a desktop viewer or console app. The loopback test also
  confirms an authenticated peer cannot send telemetry without a valid frame
  HMAC.
- [x] Add a standalone Wii Companion CMake project. The devkitPro Wii profile
  configures and links `proteus-companion-wii.elf`, then packages the app as a
  `boot.dol`; its red screen reports Wii system identity, DHCP/IP/network
  details, MAC address, and an explicit disconnected SDK session state. This
  is compile/link/package evidence only; no emulator or hardware screen or
  network result is claimed.
- [ ] Build a desktop Workbench connection/session viewer with logs, capability
  reporting, runtime metrics, recording, and report export. Include a
  `Connect Companion` action that accepts the console IP and shows session
  status; define and validate the authenticated desktop-initiated connection
  path before exposing it to a LAN.
- [ ] Expand the Wii app with bounded local logging, app-owned SD/USB report
  storage, reconnect behavior, and authenticated desktop connection; add the
  Wii U/WUT companion app. Validate screen, network, and storage separately on
  emulator/hardware.
- [ ] Add opt-in Engine counters and crash-report metadata where platform APIs
  permit. Never perform network or allocation work in a fatal crash context.
- [ ] Investigate SDK-managed controller visibility first. General Bluetooth
  host/pairing support is a separate per-platform feasibility effort; WPAD and
  KPAD input support does not imply arbitrary Bluetooth device access.

See [Proteus Companion and Debugger](docs/companion-app.md) for architecture,
protocol boundaries, storage/logging behavior, Bluetooth limits, and gates.

## M23 — Independent Toolchain and Engine repositories (planned)

- [x] Keep Proteus Toolchain independently configureable, installable, and
  consumable without SDK Manager or Engine source. Preserve explicit platform
  selection, environment-based SDK discovery, exact vendor toolchain override,
  and no downloads during CMake evaluation. A standalone CMake install project
  now installs the platform registry, wrappers, and modules; a separate Linux
  consumer configured and built through the installed dispatcher.
- [ ] Publish versioned Toolchain releases from a dedicated GitHub repository;
  remote repository creation is waiting on valid GitHub authentication and
  repository naming/visibility.
- [x] Remove source-checkout parent-directory assumptions from the standalone
  Toolchain install bundle;
  make its platform registry, wrappers, and find modules owned by the
  standalone project and install as one relocatable package. The legacy script
  continues to serve existing Manager installs.
- [ ] Make Proteus Engine independently configureable and packageable from its
  own repository with the Toolchain package selected by version. Keep each
  target build explicit and record SDK/compiler/ABI/dependency fingerprints.
- [x] Configure, build, and install a copied Engine source tree using the
  installed Toolchain bundle and an explicit host dependency prefix, without
  parent-checkout CMake files. This native Linux probe disabled glTF because
  the pinned cgltf source was unavailable offline; version locking, console
  profiles, and source-owned dependency provisioning remain open.
- [ ] Define separate repository manifests, release tags, changelogs, CI, and
  issue workflows for Toolchain and Engine. Add pinned development dependencies
  from the Manager checkout while retaining compatible source-build workflows.
- [ ] Add GitHub Actions package builds for Linux x86_64 and Android NDK where
  runners and licenses permit; add console profiles only on authorized,
  explicitly provisioned self-hosted runners. Publish manifests that separate
  configure, compile, link, package, emulator, and hardware evidence.
- [ ] Add a tagged/manual artifact workflow for the standalone Toolchain bundle
  and Linux x86_64 Engine development package, including SHA256 and status
  manifests validated by `schemas/component-artifact.schema.json`. The workflow
  is authored and syntax-checked but has not yet run in GitHub Actions; Android
  and console packages remain open.
- [ ] Extend SDK Manager's GitHub release check to report whether each
  Toolchain/Engine release has an archive, manifest, and checksum asset. This is
  implemented but not yet built; it is metadata discovery only. Download,
  schema validation, staged install, and selected-version switching remain open.
- [ ] Add SDK Manager release discovery, compatibility selection, download,
  staged install, integrity/provenance checks, rollback-safe profile switch,
  offline artifact import, and update flows for Toolchain, Engine, and portlibs.
  Vendor SDK download is only available through authorized provider workflows.
- [ ] Keep Project Manager and Project Editor separate components. Project
  Manager lists/creates/loads Engine Editor projects; Project Editor authors
  scenes/UI and exports target binaries using the selected profile.
- [x] Keep both Editor frontends: the ImGui frontend has its own docking,
  Inspector, project file browser, project-root asset picker, and image Quick
  Select, with no requirement that its chrome use Engine NodeUI widgets. The
  ImGui viewport remains a custom scene preview; Engine renderer integration
  remains open. Decoded TextureRect image rendering is implemented with cached
  SDL2_image textures for both ImGui renderer backends; fresh SDLRenderer2 and
  OpenGL3 Debug builds linked. Actual on-screen image output and CI execution
  remain unverified.
- [ ] Validate independently installed toolchain and Engine packages with
  external CMake consumers before extracting/publishing remote repositories.
  Never claim a platform build from path discovery or a static archive alone.

The current in-tree `proteus-toolchain/` and `engine/` projects are the
preparation area for this split. No remote repository creation or publishing
has happened yet. See
[`docs/architecture/repository-boundaries-and-engine-artifacts.md`](docs/architecture/repository-boundaries-and-engine-artifacts.md).
