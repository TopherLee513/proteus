# Proteus roadmap

Proteus has two release deliverables, the native Workbench and the portable runtime. The standalone toolchain supports both and can build external CMake projects without linking the runtime.

| Component | Source | Current scope |
| --- | --- | --- |
| Workbench | `manager/` | Shared host services, CLI, and Dear ImGui GUI with SDL2. SDK profiles, source acquisition, CMake jobs, logs, and install inventory. |
| Toolchain | `proteus-toolchain/` | Platform selection, vendor toolchain discovery or overrides, managed target prefixes, and dependency find modules. |
| Runtime | `engine/` | C ABI core, SDL2 and companion libraries where available, raylib integration, and optional silent FFmpeg video. |
| Native dependencies | `dependencies/host/` | Pinned native development bundle shared by Workbench and native Engine. Console builds use target SDKs and portlibs. |

## SDK Manager and network roadmap

- [x] Rename and clarify the shared native dependency bundle; add an explicit SDK Manager plan/confirmed setup action with compiler fingerprinting.
- [ ] Move all native dependency fetching behind the Manager workflow; make the root CMake manager release build consume an already prepared prefix or fail with a clear setup instruction.
- [ ] Extend SDK Manager acquisition with provider-specific preview, pinned source/archive provenance, destination isolation, compiler verification, and update status for PS3DEV, NXDK, LibXenon, and VitaSDK. Keep ReXGlue in a distinct host-tool catalog.
- [ ] Use provider adapters behind one SDK inventory; retain dkp-pacman for devkitPro packages and keep unrelated vendor SDKs in separate roots. Only add a Proteus-signed portlib catalog after staged ownership, licensing, provenance, signature, and rollback checks are implemented.
- [ ] Add reviewed SDL2 source clone + patch-series support, with PS3's SDL 2.0.13 geometry gap as the first compatibility probe. Require a linked consumer and renderer behavior test before declaring support.
- [x] Add bounded versioned TCP framing and a persistent C client/server API; the native loopback exchange passes, and Wii U SDL2_net plus PS3 PSL1GHT libnet compile/link probes pass. Device networking and cross-platform interoperability remain open.
- [ ] Validate short/fragmented transfers, malformed frames, reconnect behavior, network interface startup, and actual Wii U ↔ PS3 communication; add transports for other supported targets.
- [ ] Add an opt-in host debug service for target logs, frame timing, memory counters, and capability reports. Separate transport probes, emulator evidence, and physical hardware results.
- [ ] Explore a Proteus homebrew catalog for open-source applications and tools with pinned upstream revisions, reviewed patches, platform build/link evidence, license notices, and redistribution checks. Keep proprietary SDKs and restricted assets outside the catalog.
- [ ] Explore optional console companion apps that report runtime diagnostics and performance to the SDK Manager over a paired local-network protocol, then add explicit file transfer/install support with per-console adapters and user confirmation. These are product concepts until the protocol, device permissions, and target implementations are reviewed.

## ProteusSDK project and editor direction

ProteusSDK is the project and editor layer above four independently usable
parts: Proteus Engine (runtime and graphics backends), Proteus Toolchain
(CMake target environments and build settings), Proteus SDK Manager (SDK and
portlib discovery/management), and the Proteus Workbench services (project
build and artifact workflows). The editor must compose these services without
making Engine a requirement for arbitrary CMake builds.

An editor project is a directory containing `proteus.project` at its root.
That file is versioned JSON metadata, not a build script. `proteus --init`
creates the initial project scaffold in an empty current directory, and
`proteus-gui` opens a metadata form when the current folder has no manifest.
The Editor is a distinct workspace with dockable Project Files, Scene Tree,
Viewport, Node Inspector, and Output windows. Project and Build Settings open as
separate windows. Output can be hidden to give the central viewport more room;
panels can be moved, resized, docked, and tabbed. The viewport is not yet a
running game preview. Layout is stored in the Proteus workspace; machine SDK
paths, credentials, and build directories do not belong in the shared manifest.
`docs/proteussdk-projects.md` defines the current version 1 manifest and scene
document/editor workflow.

The default `proteus --init` scaffold now links `Proteus::proteus-sdl2` and
creates a window/renderer executable, copies the sample asset bundle, and
installs assets beside the executable. The game testbed bundles an original
mascot PNG, PCM WAV, DejaVu Sans font plus license, JSON, and glTF fixtures.
Image/font/audio paths use the installed Engine support modules where present;
native SDL2 WAV playback remains available without SDL2_mixer. The sample scene
JSON can be loaded by the bounded runtime loader when the optional JsonCpp
target is available; the generated SDL2 sample renders supported scene/UI nodes.
Console scene loading is compile/link verified, but target rendering remains
unverified.

Scenes use a Godot-inspired parent/child node tree, with Proteus-owned types
and serialization. The Editor now creates/saves schema-v1 documents with
`Node`, `Node2D`, `Node3D`, and `Control` roots; it can add child nodes and edit
their names/types. This host-side document workflow does not instantiate Engine
objects or drive the viewport. Stable ownership, lifecycle, coordinate,
serialization, and resource-reference rules remain open. Keep Godot and
godot-cpp integration downstream of the two alpha gates.

The Engine now has a Proteus-owned typed value subset (`Vector2/3/4`, packed
arrays, `Array`, `Dictionary`, and `Variant`), component attachment, a parent-
child Node hierarchy, and an SDL2 UI layer for `TextureRect` and `Button`.
Optional Wii U GX2 and PS3 RSX UI adapters also submit native Button and
TextureRect geometry. Text uses SDL2_ttf where available; it is unavailable in
the current PS3 SDK profile.
`AudioStreamPlayer` supports queued WAV and optional SDL2_mixer formats;
`VideoStreamPlayer` remains an optional synchronous FFmpeg path and is
unavailable on the current console profiles. The game testbed's `--menu` mode
constructs a sample menu in C++; its `.scene.json` can be loaded by the bounded
runtime loader when the optional JSON dependency is enabled. See
[runtime scene/UI](docs/runtime-scene-ui.md).

## Engine and rendering direction

Use SDL2 as the default platform layer for video, presentation, input, and audio where the target port implements them. Prefer the port's accelerated renderer and retain software rendering as a fallback. The game testbed has an OBJ fallback and compiles against a cgltf-backed static glTF importer for triangle geometry, transforms, UVs, vertex colors, and base-color references. Linux, Wii, Wii U, and PS3 importer/sample compile-link evidence is recorded; actual glTF runtime output remains unverified. Keep a target and feature matrix with separate compile, link, package, and device results.

Prioritize Linux, Wii U, and PS3 for the renderer path. Follow with the existing Wii, GameCube, Android, Windows, Xbox, and Xbox 360 toolchain work as SDKs and SDL2 ports permit. Evaluate WebAssembly as a separate target with its own browser input, audio, and asset-loading behavior. Keep native GX, GX2, and RSX rendering optional for features beyond SDL_Renderer. The raylib native adapters start with color conversion and clear on a caller-owned target.

Keep SDK and project build services independently usable. The Editor is becoming
the main application; SDK Manager and Portlibs Manager are reachable as manager
tools and will move under a Managers submenu as the Editor grows. Continue with
project discovery, Engine-backed asset previews and scene tools, with build
services available to both Editor and CLI. Establish Proteus-native engine
types and document their layout, coordinate conventions, serialization, and
ownership. Evaluate adapters for Godot types and `godot-cpp` in the downstream
Godot integration after both alpha gates pass.

Common file formats need a platform-scoped dependency plan before scene/resource
loading grows. The local SDK audit found JsonCpp/TinyXML2 in shared devkitPPC
portlibs, json-c in the PS3 prefix, and compile evidence for the existing cgltf
importer on Linux/Wii/Wii U/PS3. INI support and consistent per-target parser
selection are still open; a discovered archive or source recipe is not a
validated Engine capability. Track exact package, build, link, and runtime
status in [the file-format dependency matrix](docs/file-format-dependencies.md).

Godot remains a planned post-alpha integration, not an implementation target
for the current Engine. Research indicates that Godot's MIT license permits
reuse with notice preservation, while its third-party code has separate terms;
its SCons build, resource systems, and renderer are not drop-in CMake libraries.
Audit individual modules and license/build constraints before cherry-picking.
The GLTF module is not standalone. Godot's Compatibility renderer targets
OpenGL/GLES, so GX2 and RSX need distinct shader compilers/backends. CafeGLSL is
a Wii U GX2 compiler candidate; PS3's documented PSL1GHT shader flow depends on
the discontinued proprietary Cg Toolkit. The matrix records a restricted
per-backend shader plan and explicit reject behavior for unsupported features.

The Project Editor is the primary screen. Its target picker includes Linux, Android, Wii, Wii U, and PS3; Android APK export has additional Gradle/SDK prerequisites. Its **Project** menu builds the Engine, project, or both; an inline **Build Engine** button appears until the Engine package is installed for the selected target. **Managers → SDK Manager** opens the secondary SDK workspace, with SDK discovery/selection and install/update operations. **Managers → Portlibs** opens a separate package inventory/catalog screen. Portlib source recipe builds remain unavailable until the Manager has a safe staged build service. Green status means the selected profile passed its C/C++ compile, link, and target-architecture probe; it does not mean package, emulator, or hardware validation passed. Use `recipes/sdk_manifest.json` as the setup metadata source and `docs/platforms/sdk-management.md` for user guidance.

Initial ProteusSDK target-build templates live in `templates/proteussdk/build_profiles.json` for Linux, Android, Wii U, and PS3. They capture SDK requirements, CMake dispatcher arguments, configurations, and artifact/packaging boundaries; they are not yet consumed by the Workbench. Keep project identity portable and resolve machine paths from selected SDK profiles. Godot Editor export templates for Wii U/PS3 remain downstream of the alpha gate.

The future Proteus Engine Editor is a separate product layer built with Proteus Engine. Users create and edit Engine projects independently from target SDK selection; choosing an SDK selects a compile and packaging destination. A Godot project/export-template path remains a downstream integration. Optional pinned `godot-cpp` binding compile smoke tests can be used to assess compiler and ABI compatibility before that integration; they are disabled by default, require a full reviewed commit hash and user-provided source checkout, and do not establish Godot platform/runtime support. Keep `godot-cpp` out of the current runtime and Workbench dependency graph. Godot project loading, platform OS/display/audio/input adapters, export templates, and packaging remain downstream work.

Follow [MILESTONES.md](MILESTONES.md) and [the Editor roadmap](docs/editor-roadmap.md) for sequencing. The early Editor bootstrap is a product shell and project-build vertical slice; it does not waive the Runtime/Workbench alpha gates or start Godot integration. The Workbench alpha still requires reproducible Linux and Wii U build workflows. The runtime alpha still requires a Linux reference and a physical Wii U sample, including the GX2 vertical slice. PS3 is the next priority console.

Use [verification.md](docs/verification.md) for recorded results and [platform status](docs/platforms/status.md) for current support. [AGENTS.md](AGENTS.md) defines engineering constraints and acceptance criteria.

## Historical feature branch progress (2026-12-14)

At that checkpoint, `feature/engine-suite-roadmap` was pushed from `dev-beta`
at `316f889`. The first incremental M1 follow-up emits a compiler/SDK fingerprint
after `project()`, preserves a preexisting CMake project hook, and has a passing
regression fixture for paths containing spaces. The full configured CTest suite
passes 15/15 after the native Engine smoke workflow was made offline-safe.
Remaining M1 items and all Runtime/Workbench alpha gates remain open; this is
not a declaration that the whole toolchain or platform suite is complete.

## Physics and shader progress (2026-12-19)

The Wii U GX2 scene UI adapter now draws Buttons, Labels, and TextureRects in
application-owned TV/GamePad passes; its devkitPPC source/link probe and a
separate installed-package consumer link pass. The PS3 RSX scene UI adapter
draws Button backgrounds and TextureRects through the existing native RSX
pipeline; the PS3DEV source/link probe and installed-package consumer link
pass. Both results are compile/link evidence only. No console UI pixels have
been validated, and the current PS3 SDK lacks SDL2_ttf.

The optional Engine physics vertical slices now include Box2D-backed 2D and
Bullet-backed 3D box and sphere bodies behind Proteus-owned C++ and stable C APIs. The
Bullet path passes Linux simulation and installed C-consumer checks and
compiles/links as Wii U and PS3 consumer executables; PS3 now uses a tracked,
target-scoped compatibility header for Bullet's unavailable `memory.h`. No
physics target has been run on hardware, and scene serialization/component
integration is still open. The native GX2 shader source contract and GLSL
syntax/stage-link checks pass on the host; authentic CafeGLSL/GFD packaging is
still unverified. See [verification](docs/verification.md),
[physics/ECS evaluation](docs/engine/physics-ecs-evaluation.md), and the
[graphics matrix](docs/compatibility/graphics.md).

Workbench Build Settings now exposes Lua, Box2D, and Bullet as session-scoped,
optional Engine features, and the manager accepts only these documented
Engine-specific switches. The GUI compiles and links; the configured host
CTest suite passes 15/15, including the new manager option-validation case.
This makes the physics adapters selectable for future Engine builds; it does
not validate dependency fetching or target runtime behavior through the GUI.

The Bullet 3D adapter now creates dynamic or static spheres alongside boxes
through both public APIs. The Bullet-enabled Engine suite passes 39/39 host
tests, and updated C consumers compile/link for GameCube, Wii, Wii U, and PS3.
An Android arm64 consumer also links against NDK r30 as an AArch64 PIE. These
target ELFs remain compile/link evidence only; collision events, joints,
rotational collision validation, APK/device validation, and scene-node
ownership are still future work.

Bullet bodies now also expose finite-checked angular velocity set/get through
the Proteus C++ and stable C interfaces. Linux simulation tests verify that
angular velocity updates body orientation, reject non-finite values, and reject
stale handles. The full 39-test host suite and installed C-only consumer pass;
updated consumers compile/link for Android arm64, GameCube, Wii, Wii U, and
PS3. The console and Android artifacts were not executed on target devices.

The Bullet adapter also exposes per-body friction and restitution values through
its C++ and C interfaces. The API rejects negative/non-finite friction and
restitution outside `[0,1]`; Linux API tests and an installed C-only consumer
pass, and the C ABI consumer links across the same five target profiles.
A host simulation verifies upward sphere velocity after an elastic floor
contact and reduced box sliding speed with higher friction. Console response
still needs validation.

The Bullet adapter now reports touching points from the latest simulation step
through Proteus-owned contact records: body handles, world position, normal,
separation distance, and normal impulse. Host tests confirm settled floor
contacts and empty/out-of-range queries, and the C consumer links on Android
arm64, GameCube, Wii, Wii U, and PS3. Contacts are snapshot queries; callback
delivery, scene-node ownership, and target runtime behavior remain open.

The Bullet shape set now includes Y-axis capsules for character-like bodies.
The Linux suite checks valid creation, rejects zero radius/height, and covers
body destruction; an installed C-only consumer passes and updated C ABI
consumers link across Android arm64, GameCube, Wii, Wii U, and PS3. Character
controller behavior and target simulation remain open.

The 3D physics interface now supports closest-hit ray segments with Proteus
body handles, hit position, surface normal, and normalized segment fraction.
Host checks cover capsule hits, valid misses, and invalid zero-length or
non-finite endpoints. The installed C-only consumer passes, and C consumers
link for Android arm64, GameCube, Wii, Wii U, and PS3. Scene selection and
target runtime behavior remain unverified.

Body position updates now refresh the rigid transform, interpolation state,
motion state, and broadphase AABB, so teleports are visible to later physics
queries. Linux tests cover set/get, invalid coordinates, and destroyed handles;
the installed C-only consumer passes and the C ABI links across Android arm64,
GameCube, Wii, Wii U, and PS3. Target behavior remains unverified.

The Box2D 2.4.1 Engine adapter and C consumer now also compile/link on Android
arm64, GameCube, and Wii using its pinned source. These additions broaden the
source-built physics matrix; the Android profile still lacks SDL2/media
dependencies for a complete application, and no target binary was executed.
PS3 renderer follow-up: Dear ImGui now has an experimental native RSX path
(`proteus-imgui-rsx`) that uses SDL2 only for platform events/time and Proteus
RSX for indexed textured draw commands. The PS3 SDK SDL2 headers are 2.0.13;
the SDLRenderer2 ImGui target is now capability-gated and omitted when
`SDL_RenderGeometryRaw` is unavailable. Source/link probes pass, but the latest
complete Engine build and installed consumer check did not finish, and no PS3
runtime or visual test has been performed. GX2 ImGui and device validation
remain ahead.
Wii U follow-up: the native GX2 ImGui renderer is now implemented as
`Proteus::proteus-imgui-gx2`, with SDL2 event/time input, font-atlas and RGBA
texture upload, per-command clipping, and indexed draw ranges. It compiles and
links with devkitPPC 16.2.0, installs as part of the Engine package, and an
independent C consumer links the installed target. No Wii U/emulator rendering
or input behavior is confirmed yet. PS3 RSX has the parallel backend, but its
complete installed-consumer check remains open.

## Project Manager and installation layout (v0.0.22 direction)

The standalone Engine-backed Project Manager is the first application built as
an ordinary Proteus Project. Its first native slice uses NodeUI and the
project-library host service for discovery, metadata, target selection, and
build requests. It still depends on host Workbench services, so this slice is
not Android-ready. Next, separate portable project/scene models from host-only
POSIX, Git, SDK, and process services, then share UI components between Project
Manager, SDK Manager, and Editor.

The proposed Linux machine-wide root is `/opt/proteus`, with binaries and
shared resources, `toolchain/`, `engine/<platform>/<abi>/`,
`portlibs/<platform>/<abi>/`, and Proteus-managed SDKs under `sdks/`. Vendor
SDKs remain read-only external trees; devkitPro can stay at `/opt/devkitpro`
and is referenced by SDK profiles. Mutable config, state, and caches remain in
XDG user directories. The default prefix changes only after relocation,
permissions, ownership, and migration tests exist. See
[installation layout](docs/architecture/install-layout.md).

Android Project Manager and Editor builds are planned without SDK Manager or
host build services. Android app support requires a portable frontend/model,
Android application packaging, and separate APK, emulator, and device evidence.
