# Proteus — Codex engineering instructions

## Mission
Build an engine-independent native game portability bridge and cross-compilation framework. The portable runtime and Workbench are equally first-class deliverables. Runtime modules remain optional for build-only consumers. Enable users to import local C/C++ projects or Git repositories, build libraries as isolated portlibs, and build applications for desktop, mobile and homebrew consoles. SDL2 is the preferred target runtime backend; raylib is an optional target portlib. Build-only consumers require neither. Godot 4.3 export templates are downstream work, deferred until Proteus Runtime and Workbench both reach alpha. Use CMake and CTest; prefer C++17 for portable runtime and C++20 for host tools only where supported. Expose a stable C ABI for runtime libraries. Use MIT for original code unless owner specifies otherwise; preserve third-party licenses.

## Non-negotiable boundaries
- Host workbench and target runtime must build independently. No GUI, Git client, package manager or host dependencies in console binaries.
- Never require every SDK to configure a build. Missing SDKs produce explicit unavailable status, not global failure.
- No claims of successful builds or hardware support without logs and tests. Distinguish detected, configured, compiled, linked, packaged, emulator-tested and hardware-tested.
- Never silently modify imported sources, upstream repositories, global SDK installations or user branches. No automatic push, fork, destructive reset or privileged installation. Ask before remote mutations or installing tools. Build scripts are executable untrusted code: require approval before running newly imported projects; do not claim sandbox isolation unless implemented.
- Use argument-vector process launching, not shell interpolation. Redact credentials; never store tokens in manifests or logs. Preserve cancellation and exit status. Do not bundle proprietary SDKs or redistribute restricted artifacts.
- Keep public interfaces documented with Doxygen. Avoid speculative universal APIs; implement vertical slices first. No fake success stubs.

## Repository layout
Three separate projects. The manager is the root CMake build. It does not use Proteus.cmake for its own release build.

```text
CMakeLists.txt                 # Proteus Manager
manager/core/                  # proteus-core, the front-end library
manager/cli/                   # proteus
manager/gui/                   # proteus-gui
proteus-toolchain/             # Proteus.cmake, platform wrappers, find modules
cmake/toolchains/Proteus.cmake # public source-checkout entry point
cmake/Proteus.cmake            # compatibility entry point
engine/                        # Proteus Engine, a project the manager configures
engine/include/proteus/        # engine headers, including types.hpp
engine/src/                    # engine, SDL2 bridges, raylib SDL2 platform layer
dependencies/host/             # pinned native Workbench + Engine dependency build
recipes/portlibs.json          # portlib and console-fork repository manifest
recipes/ schemas/ docs/ tests/
```

Manager targets are `proteus-core` (`Proteus::manager`), `proteus`, and `proteus-gui`. Engine targets are exported from the engine build as `Proteus::proteus-engine` and the SDL support libraries. Linux project builds from the manager use the native compiler. Console project builds use the Proteus.cmake copy the manager installs under its workspace `toolchain/` directory. Build the manager and the engine in separate binary directories.

Native Manager and Engine builds share the pinned bundle in `dependencies/host/`: SDL 2.32.0, SDL2_image, SDL2_mixer, SDL2_ttf, SDL2_net, raylib 5.5 built against that SDL, Dear ImGui, jsoncpp, and nlohmann-json. The normal native CMake build uses `build/dependencies/native`; the SDK Manager can prepare a workspace-local copy after a plan and explicit confirmation. Legacy `PROTEUS_HOST_PREFIX`/`PROTEUS_HOST_DEPS_BUILD` cache options remain aliases. These are native development libraries, not console portlibs. Console builds use target SDK packages. `engine/include/proteus/sdl2_compat.h` selects available calls at compile time.

## SDK matrix and toolchains
Create descriptors and adapters for GameCube (devkitPPC/libogc/GX), Wii (devkitPPC/libogc/GX), Wii U (devkitPPC/wut/GX2), PS3 (PSL1GHT/RSX), PS4 (OpenOrbis, validate available graphics interfaces), PSP (PSPSDK/GU), PS Vita (VitaSDK/GXM), Android (NDK/GLES/Vulkan), Linux (GCC/Clang/OpenGL/Vulkan), Windows (MSVC/MinGW, later). Reserve original Xbox/nxdk and Xbox 360/libxenon; rexglue is a separate recompilation workflow, not a native Xbox 360 SDK.

Provide wrapper toolchains GameCube.cmake, Wii.cmake, WiiU.cmake, PS3.cmake, PS4.cmake, PSP.cmake, Vita.cmake, Android.cmake, Linux.cmake, Windows.cmake. Prefer SDK-provided toolchains (including powerpc*.cmake) where available; discover actual paths/version rather than assuming filenames. Allow explicit user-selected toolchain and compiler overrides. Record architecture, endianness, ABI, sysroot, compiler versions, linker flags, SDK identity and supported packaging. Use CMAKE_FIND_ROOT_PATH modes to isolate target dependencies while finding host tools on host. Use static-library try_compile only where necessary; still require actual link tests. Never execute target binaries on host. Use per-platform presets and local CMakeUserPresets.json for machine paths. Keep generated presets outside tracked source unless explicitly requested.

## Unified Proteus toolchain (first implementation priority after M0)
Provide `cmake/toolchains/Proteus.cmake` as the public CMAKE_TOOLCHAIN_FILE entry point. Require an explicit PROTEUS_PLATFORM for cross builds; allow native host detection only for an explicitly requested native profile. Never infer target from host CPU. Normalize platform IDs, validate against a registry, and dispatch to exactly one platform wrapper. Wrappers include the selected SDK-provided toolchain by absolute path, or a maintained fallback when no SDK file exists. Support PROTEUS_SDK_ROOT, PROTEUS_SDK_TOOLCHAIN, PROTEUS_WORKSPACE, PROTEUS_ABI and PROTEUS_PROFILE. Explicit overrides win over workspace configuration and SDK discovery. Reject incompatible overrides and recursive includes. Do not replace SDK compiler/linker flags or CMAKE_SYSROOT blindly. Toolchain evaluation must be idempotent, work before project(), and survive nested try_compile via CMAKE_TRY_COMPILE_PLATFORM_VARIABLES. Do not download or build dependencies during toolchain evaluation.

Example (proposed interface):
```sh
cmake -S /path/to/project -B build/wiiu-release \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/proteus/cmake/toolchains/Proteus.cmake \
  -DPROTEUS_PLATFORM=wiiu -DPROTEUS_WORKSPACE=/path/to/workspace \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/wiiu-release --parallel 2
```
Use a new binary directory whenever target, compiler, ABI or SDK changes. Record a fingerprint and reject incompatible reuse. Export resolved toolchain diagnostics. No host runtime dependency is required to use the toolchain.

## Managed sysroots and CMake integration
Maintain Proteus-owned sysroot overlays at `~/.local/proteus/platforms/<platform>/`, each with `include`, `lib`, `lib/pkgconfig`, `share`, and package manifests. Keep SDK sysroots and vendor portlibs separate and read-only. The overlay is a dependency search root, not automatically the compiler's CMAKE_SYSROOT; preserve SDK libc, startup objects and compiler sysroot. Add overlay to CMAKE_FIND_ROOT_PATH and configure target prefix discovery consistently with SDK conventions. Host programs use NEVER root mode, target libraries/includes/packages use ONLY for cross builds; preserve necessary SDK-specific behavior explicitly. Configure pkg-config with target-only search paths and correct prefix rewriting; test actual emitted paths. Never leak host headers or libraries into target builds. Native profiles may use host system dependencies deliberately.

Stage packages into temporary prefixes with ownership manifests; publish atomically under a lock, reject collisions and support rollback. Separate Debug/Release or incompatible ABI variants. Keep host tools in a distinct host prefix. Provide package inventory, uninstall, rebuild, dependency invalidation, and reproducible lockfiles. Do not mix architectures even when SDKs share a compiler.

Support standalone CMake projects, add_subdirectory, find_package(Proteus CONFIG REQUIRED), exported namespaced targets, install/export, CPack where appropriate, CTest, presets, toolchain-only consumption, FetchContent and ExternalProject with explicit dependency policies. Keep runtime, host services, CLI, GUI, examples and tests independently selectable. Build host generators in a separate native configure. Support CMAKE_BUILD_TYPE and multi-config generators where compatible; use per-config install prefixes. Validate relocatable installed packages with an independent consumer. Pin dependency revisions; persistent source cache and separate build directories; no network needed for offline locked builds. Provide optional helpers for external projects without requiring source edits. Do not promise arbitrary third-party CMake projects compile without porting.

## Community portlibs discovery and rebuild
Support configurable community recipe catalogs, SDK package metadata, Git repositories and local recipes. Initial adapters should investigate devkitPro portlibs sources and package recipes, VitaSDK packages and other platform community repositories; verify actual availability and license before adding a recipe. Discover and import recipes with provenance, upstream revision, patches, dependency graph, build commands, license and platform constraints. Distinguish prebuilt SDK packages, source-rebuildable recipes, and unsupported/unavailable sources. Offer explicit use-existing, rebuild-from-source, and custom-patch modes. Rebuild into Proteus-owned sysroots, never vendor SDK directories; adapt hardcoded install paths through reviewed patches or staging. Require approval before executing imported recipe scripts. No automatic execution from discovery. Support dry-run, dependency rebuild, pinned revisions, offline cache and build logs. Validate architecture and linked consumer before marking a port usable. Catalog discovery does not guarantee a working port or permission to redistribute it.

## Workbench services
Implement reusable host service library with CLI parity before GUI. Services: SDK discovery/validation, workspace registry, Git source manager, recipe registry, dependency resolver, process runner, build scheduler, artifact registry, packaging/deployment adapters, diagnostics. Emit structured events and JSON results; stream stdout/stderr with job IDs, elapsed time, cancellation, exit codes. Persist versioned workspace manifests and build histories. Keep credentials in OS credential helpers. Use configurable workspace root, no hardcoded absolute paths.

Source manager: import local folder (read-only by default), clone URL, select tag/commit/branch, create local branch or worktree, inspect diff/status, fetch on request, optionally fork using authenticated provider CLI/API with explicit approval. Git clone and remote fork are different operations. Support non-Git local projects and optional source snapshots. Pin exact commits and patch hashes; preserve dirty source and never overwrite it. Support separate worktrees for platform patches. Provide patch series with applicability checks and upstream provenance.

Build pipeline: inspect source -> resolve recipe and dependency graph -> validate SDK -> configure -> compile -> link/test -> stage install -> package -> record provenance. Support CMake first, then Make and Autotools adapters; Meson and SCons later through the generic adapter interface. Do not implement Godot-specific build tooling before the alpha gate. Allow custom commands only after approval. Detect build systems but require user choice when ambiguous. Expose build type, jobs, generator, feature flags, toolchain, target, install prefix, environment overrides, clean/rebuild, dry-run and exact reproducible command preview. Build host generators separately from target code. Support offline/cache mode, bounded parallelism and per-job logs. Do not assume arbitrary libraries can be ported automatically.

## Portlibs
Use a managed prefix such as ~/.local/proteus/platforms/<platform>/; stage each package separately before merging or generating an aggregate prefix. Never install globally by default. Manifest includes source URL/revision/hash, license, dependencies (host vs target), build adapter, patches, platform overrides, CMake options, outputs, ABI fingerprint and test status. Resolve DAG, detect cycles, cache by full build inputs, track ownership and reject file collisions. Provide uninstall/rebuild and dependency invalidation. Generate CMake package config or pkg-config metadata where appropriate; isolate PKG_CONFIG_LIBDIR/SYSROOT_DIR from host. Integrate SDK-native portlibs as external read-only dependencies where available. Export headers, archives, license and provenance. Prefer static libs on consoles where required.

First recipes: SDL2 (pin 2.x, not SDL3), raylib, Dear ImGui. Start with Linux native, then Wii U; inspect existing community ports and upstream platform support before writing patches. For SDL2 validate video/events/audio separately. For raylib validate core, rlgl, textures and input; native GL assumptions may require backend changes. Never equate a static archive with a working graphical application. Build small linked samples for each. Use zlib or another small portable library as initial dependency-pipeline smoke test. Use generic external CMake fixtures and arbitrary user projects; no project-specific adapters.

## Runtime and rendering
Implement platform capability query, logging, clocks, filesystem, threading, synchronization, memory/alignment, input and audio as independent modules. Account for big-endian serialization, GPU byte order, cache flushes, DMA, alignment, limited RAM, SDK-specific thread primitives and lifecycle. Use explicit error codes and unsupported feature reporting. No assumption of POSIX or dynamic loading everywhere.

Design Proteus::gfx as a small explicit renderer interface: device, capabilities, swapchain/display, buffers, textures, samplers, shader/pipeline, render pass, draw, upload, synchronization and resource lifetime. Start with clear/triangle/textured quad, then indexed meshes, depth/blend/scissor, render targets and basic lighting. Provide native Linux OpenGL backend first, then GX2. Add GX, RSX, GXM, GU and PS4 backends after platform probes. Android GLES/Vulkan and Linux Vulkan follow; Windows later. Keep backend selection compile-time or runtime as platform allows. Use handles and documented ownership; avoid leaking native types into portable headers. Include backend-specific escape hatch.

OpenGL compatibility: optional separate facade, initially a documented subset of GL/GLES (buffer/texture objects, vertex attributes, draw, state, shader subset). Map state to explicit pipelines; validate enums and report unsupported calls. Do not claim OpenGL conformance. Investigate existing wrappers before duplicating them. GX/GU fixed-function paths need restricted material/shader emulation; not general GLSL.

Vulkan compatibility: initially a Vulkan-inspired portable API and native Vulkan backend, NOT a Vulkan ICD or full Vulkan implementation. Later evaluate a restricted Vulkan-call facade with explicit feature limits. Do not expose unsupported compute, descriptor models, synchronization or SPIR-V capabilities as implemented. No promise of arbitrary Vulkan apps running on legacy hardware. Maintain compatibility matrix per call/feature/backend.

Shader tooling: host-side offline compilation, reflection and per-backend binary packaging; pin tools and record formats. Investigate legal SDK-compatible compilers for GX2/RSX/GXM/PS4; do not assume GLSL/SPIR-V translation exists. Begin with known-good native shaders and portable fixed material definitions. Add golden image tests with tolerances, resource lifetime tests, memory budgets and capability validation.

## GUI / Dear ImGui
Host GUI uses Dear ImGui (pinned upstream docking branch or release supporting desired docking features) with SDL2 + OpenGL initially; keep Vulkan optional. Use dockable panels, menu bar, status bar, persistent layouts, keyboard navigation, searchable tables, filters, theme/font settings and background jobs. No blocking builds on UI thread. UI calls host services only; CLI and GUI share validation and execution. Provide extension registry for panels, commands, SDK adapters, recipe providers and deployment providers; version interfaces. Start with compile-time registration; dynamic host plugins later, not target requirement.

Panels: Dashboard (SDK/project/build health); SDK Manager (detect, select root, validate, toolchain editor); Projects (local/Git import, branch/worktree, status); Portlibs (recipes, dependency graph, versions, patch editor, install inventory); Build Configuration (platform, ABI, preset, generator, flags, jobs, prefix); Build Queue (progress, cancel, retry); Console/Logs (filter, search, export); Artifacts (archives, headers, packages, provenance); Renderer Lab (capability matrix, samples, shader diagnostics); Deployment (device profiles and explicit transfer); Settings (workspace/cache/tool paths); Help (docs and support status). Provide source diff viewer and command preview; full IDE not required. Target-side ImGui integration is separate: implement platform input/time and Proteus draw-list renderer (textures, scissor, indexed draws, blending, font atlas). Test on Linux then GX2. Prioritize RSX next. No host GUI dependency in target runtime.

## CLI contract (proposed, implement incrementally)
```sh
proteus sdk list
proteus sdk doctor --platform wiiu
proteus project import --path /path/to/project
proteus project clone --url https://example.org/repo.git --ref main
proteus project branch --name port/wiiu
proteus port plan sdl2 --platform wiiu
proteus port build sdl2 --platform wiiu
proteus build configure --project my-project --platform wiiu
proteus build run --project my-project --platform wiiu
proteus artifact list
proteus gfx capabilities --platform wiiu
```
All commands should support --help; machine-readable --json where useful. Return nonzero on failure. Names are proposed, not existing commands.

## Milestones and acceptance gates
Follow `MILESTONES.md` as the ordered implementation checklist. M0 initializes the repository; M1 implements the dispatcher and isolated sysroots before expanding host services. M2 establishes generic project/build orchestration; M3 implements portlibs and community recipe rebuilding; M4 delivers the Workbench; M5–M8 implement runtime and graphics; M9 expands platform coverage; M10 is the dual alpha gate. Godot work is post-alpha only. Do not mark unchecked or skipped work complete.

## Alpha release gate (mandatory before Godot work)
- Runtime alpha: independently installable CMake packages and documented C ABI; native Linux reference backend and Wii U GX2 vertical slice covering lifecycle, filesystem, timing, memory, threads, input, audio, textured indexed geometry and target-side ImGui. Verify a portable sample on Linux and physical Wii U; report PS3 RSX progress separately. Provide restricted OpenGL compatibility and a native Vulkan reference backend where available, with explicit unsupported features.
- Workbench alpha: usable dockable GUI and equivalent CLI for SDK selection, local/Git import, branch/worktree management, toolchain selection, portlibs dependency resolution, configure/build/cancel, logs, artifacts and reproducible manifests. Demonstrate an end-to-end Linux and Wii U build workflow, including a linked third-party library and a native application. Validate an arbitrary external CMake project without linking Proteus runtime.
- Release gate: publish separate Runtime and Workbench alpha status, known limitations, exact SDK versions, test evidence and reproducible build instructions. Both must pass before starting Godot-specific implementation. If hardware is unavailable, mark the corresponding gate blocked rather than silently waive it. PS3 is the next priority console; its runtime must be validated before attempting PS3 Godot templates, but full support for every SDK is not an alpha prerequisite.

## Post-alpha downstream roadmap (deferred)
G0: Only after both alpha gates pass, create a separate Godot Console integration repository targeting Godot 4.3-stable. Keep Proteus engine-independent. Add generic SCons support if not already available, then a Godot-specific integration panel or extension.
G1: Prioritize Wii U and PS3. Validate each native runtime and graphics capability profile, then implement Godot platform OS/display/audio/input adapters, headless execution, PCK loading and GDScript. Investigate a restricted Compatibility renderer translation versus a dedicated renderer; do not assume OpenGL/Vulkan conformance.
G2: Implement 2D and basic 3D rendering, debug/release export templates, matching desktop editor export registrations, packaging (RPX/WUHB and SELF/PKG as appropriate), deployment and physical hardware validation. Keep unsupported features explicit. No claim of full engine compatibility.
G3: Evaluate additional Godot platforms independently. Do not let downstream engine requirements destabilize the portable runtime or delay its initial alpha.


## Testing and CI
CTest unit tests for manifests, DAG/cycles, ABI keys, process exit/cancel, source manager, capability validation and endian helpers. Integration tests with local Git fixtures and tiny CMake libraries. Linux CI builds host GUI optional and runtime independently; sanitizer jobs on host. Console CI only with legally available SDKs, explicit opt-in and recorded versions. Cross builds test compile/link/package, not target execution; emulator/hardware results separate. Record exact commands and logs. Never mark a skipped test passed. Maintain docs/platforms/status.md and docs/compatibility/graphics.md.

## First Codex session
Inspect existing repository before edits. If empty, initialize M0 only. Produce a short implementation plan, create files, run CMake configure/build/CTest for host and runtime, record results and blockers, and commit locally if repository policy permits. Do not start all console backends in parallel. Do not push without permission. Next session implement M1. Update roadmap with evidence and keep this file authoritative; ask before changing scope or architecture. If SDKs or external source are absent, use fixtures and clearly record the limitation.

## Foundation handoff
The supplied source implements a minimal core and dispatcher. Prefer environment-based SDK discovery and include vendor toolchain files rather than copying them. Add verified candidate paths only; support explicit overrides for SDK layouts without a recognized CMake file. Keep overlay prefixes separate from vendor installations. Review docs/verification.md before marking milestones complete. Do not begin Godot work before alpha.

## Historical preview checkpoints

The versioned notes below describe earlier checkpoints. Use README.md for current build commands and docs/verification.md for verification evidence.

### v0.0.2 Workbench implementation
Host core is independent of CLI and SDL2/ImGui frontend. Use ~/.local/proteus by default, _build/<platform>/<project>/<configuration> for builds and platforms/<platform> for installs. Reject incompatible prefix identity; use a separate workspace for different profiles until migration is implemented. SDK acquisition is separate from SDK bootstrap. Never automatically execute downloaded installers. Add package staging, source provenance, archive updates, cancellation, project persistence and compiler fingerprinting before alpha.


## v0.0.3 — SDL2 target backend and portlibs registry
- Use SDL2 for portable target lifecycle, window/rendering, input and audio; native graphics backends remain optional. The current backend implements initialization, shutdown and quit polling only. Console presets enable it; bare builds can opt in with `-DPROTEUS_BUILD_SDL2=ON`. Do not inject SDL2 into unrelated projects.
- Keep host SDL2/ImGui separate. Prefer SDK/community SDL2 ports and preserve platform link dependencies and startup requirements.
- Install CMake Find modules alongside toolchains. Prefer upstream config packages, then target pkg-config metadata where supported, then rooted header/library lookup. Use CMake built-in FindZLIB, FindPNG, FindJPEG, FindFreetype and FindThreads instead of duplicating them.
- Track successful Workbench/CLI CMake installs per platform using install_manifest.txt; expose `proteus list-installed PLATFORM` and GUI Installed portlibs. Missing files are reported. Direct external installs are not automatically registered.
- [ ] Validate real SDL2 ports and static transitive dependencies on Wii U and PS3.
- [ ] Implement SDL2 window/rendering, input events, audio streaming and filesystem integration.
- [ ] Add staged installs, collision prevention, version/source fingerprints, dependency graph, adoption of external packages, uninstall and rollback. Current registry is inventory only, not transactional package ownership.
- [ ] Verify GUI build and hardware packaging. Godot export templates remain post-alpha.

## Host GUI dependency ordering

## v0.0.3b installation and devkitPro policy (supersedes older paths)
Host presets install to `$HOME/.local`. The manager keeps one sysroot per target platform at `$PROTEUS_WORKSPACE/platforms/<platform>` (default `~/.local/proteus`) and uses it as the install prefix for libraries it compiles. Vendor SDK sysroots stay read-only. SDK paths precede Proteus paths. `PROTEUS_TARGET_ROOT` overrides the directory that contains `platforms/` for testing. devkitPro tab provides raw package listings, info, install, remove and full upgrade through dkp-pacman; GUI confirms before pkexec. CLI mutation commands are explicit and noninteractive. No SDK database duplication. Pending: structured package browser, transaction preview, real SDK and GUI verification, privilege policy validation, robust pkg-config isolation.

## v0.0.4 — official ImGui backends
Host GUI uses SDL2 and official Dear ImGui OpenGL3 or SDLRenderer2 backends; no raylib or rlImGui dependency. Raylib remains an optional target portlib. Use `cmake --preset host-gui` or `cmake --preset host-gui-sdl` (software renderer fallback). Build with the matching build preset. Default system SDL2 must be at least 2.0.17 for SDLRenderer2; alternatively configure with `-DPROTEUS_GUI_SYSTEM_SDL2=OFF` to fetch SDL2 release-2.32.0. ImGui is pinned to v1.91.9b; offline source overrides: FETCHCONTENT_SOURCE_DIR_IMGUI and FETCHCONTENT_SOURCE_DIR_SDL2. Host install prefix remains ~/.local; target root remains /opt/proteus.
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

For SDK installation, require reviewed full commit hashes for LibXenon source execution and HTTPS plus SHA256 for archives. Do not claim toolchain file discovery or compiler version output proves linkability. Preserve failed installations for inspection; do not overwrite existing SDKs.

SDK release resolver: preserve exact URL/digest approval, reject ambiguous host assets, never silently execute downloaded scripts or claim a provider verified without its compile/link probe.

## v0.0.9 SDK preview rules
Execute only reviewed local source recipes with full commit SHA, unprivileged, using argv arrays. Do not treat source recipe plans as verified installations. Debian bootstrap requires a reviewed local official package and independent SHA256. Preserve failed installations for inspection; do not claim rollback exists. GUI and CLI share host operations. Keep SDK-specific ABI isolation.
