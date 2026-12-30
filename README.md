# Proteus

<img src="templates/proteus-game-testbed/assets/icon.png" alt="Proteus Engine mascot icon" width="112" align="right">

See the [feature list](docs/features.md), [Node Inspector coverage and UI plan](docs/ui-node-inspector.md), [Project Manager and Editor roadmap](docs/editor-roadmap.md), [world rendering and Proteus Debugger roadmap](docs/roadmap/world-ui-debugger.md), and [installation layout plan](docs/architecture/install-layout.md) for current capabilities and planned frontend work.

Use the [documentation map](docs/README.md) to find platform, runtime, CLI,
architecture, and roadmap references.

Proteus is an engine-independent C/C++ portability project. The Workbench manages SDK profiles and builds CMake projects. The standalone toolchain selects target SDKs and dependency roots. Proteus Engine provides a small portable C API and SDL2 support libraries for applications that opt in.

**Status:** v0.0.23 development preview. Linux is the reference host. Console wrappers and SDK recipes are experimental. See the [platform status](docs/platforms/status.md), [verification record](docs/verification.md), and [alpha gates](MILESTONES.md).

Want the short version? Read [what the Proteus ecosystem offers](docs/features.md) for its advantages, verified platform highlights, future homebrew ecosystem direction, and AI contribution disclosure.

Proteus project folders are indexed by the [Project Library](docs/project-library.md). It defaults to `~/dev/ProteusProjects`, can be changed in the Workbench, and is exposed as a reusable C++ service separate from ImGui.

## Build the Workbench on Linux

Use CMake 3.21 or newer, Ninja, Git, C and C++17 compilers, pkg-config, and OpenGL development headers. SDK architecture probes also use the `file` command. For a graphical Workbench, install the development headers for your SDL video backend. On Debian or Ubuntu, a typical X11 build environment includes `build-essential cmake ninja-build git pkg-config file libgl1-mesa-dev libx11-dev libxext-dev`.

The native configure uses the pinned development bundle in `dependencies/host/`, installed under `build/dependencies/native` with sources/build files under `build/_deps/dependencies/native`. The bundle is shared by the Workbench and native Engine; target consoles use their SDK portlibs. Optional Engine FetchContent dependencies use that Engine build's `_deps` directory. See [dependency discovery](docs/dependencies.md) and [release/update behavior](docs/releases.md). The SDK Manager also exposes a plan and confirmed “Prepare Engine environment” action for workspace-local setup.

```sh
cmake --preset host-cli
cmake --build --preset host-cli
ctest --test-dir build/proteus-cli --output-on-failure
./build/proteus-cli/manager/cli/proteus sdk-list linux
./build/proteus-cli/manager/cli/proteus tool-list wiiu --json
```

`host-cli` is the native Release profile. Use `cmake --preset host-cli-debug`
and `cmake --build --preset host-cli-debug` for a separate native Debug build.
Machine-specific overrides belong in ignored `CMakeUserPresets.json`.

`tool-list` reads the host/auxiliary tool catalog without downloading or
running any entry. It keeps host tools such as CafeGLSL and ReXGlue separate
from target SDK profiles; use `--json` for structured output.

Use `proteus features resolve --project PATH --platform PLATFORM --json` to
inspect scene requirements and direct CMake links without configuring or
running a project. Its schema and verification limits are documented in
[project feature resolution](docs/cli-feature-resolution.md). Validate an
authored scene with `proteus scene validate --project PATH --json`; see the
[scene validation output](docs/cli-scene-validation.md). Inspect project
metadata and its scene summary with `proteus project inspect --project PATH
--json`; see [project inspection output](docs/cli-project-inspection.md).

Build the desktop Workbench UI with `cmake --preset host-gui` and `cmake --build --preset host-gui`, then launch `./build/proteus-gui/manager/gui/proteus-gui`. The default renderer is SDLRenderer2, with a software fallback. Use the `host-gui-opengl` configure and build presets for OpenGL3.

To build the separate Engine-backed Project Manager GUI, first install Proteus
Engine into `build/proteus-workspace/platforms/linux`, then use
`cmake --preset host-engine-gui` and `cmake --build --preset host-engine-gui`.
This preset enables `PROTEUS_BUILD_PROJECT_MANAGER`, keeps the ImGui Workbench
GUI off, and leaves the CLI enabled for the root test suite.

Install the manager with `cmake --install build/proteus-gui --prefix "$HOME/.local"`. This installs the CLI/GUI plus the Engine, toolchain, recipes, native dependency recipes, templates, and schemas under `share/proteus`; the application locates this data next to its executable, so the source checkout can be moved or removed. Set `PROTEUS_DATA_DIR` to override the resource directory. The workspace remains user-owned at `~/.local/proteus` by default, or at `PROTEUS_WORKSPACE` when set. The SDK Manager can explicitly prepare the pinned native dependency bundle for Engine development.

Create and build the starter project on Linux:

```sh
mkdir -p "$HOME/dev/ProteusProjects/FirstGame"
cd "$HOME/dev/ProteusProjects/FirstGame"
proteus --init --title "First Proteus Game"
proteus engine-project-build linux --name first-game --source "$PWD" --jobs 2
```

The command builds and installs the Engine, then builds and installs the
project under `~/.local/proteus/platforms/linux`. The first build fetches the
pinned native dependency bundle and optional cgltf source when those packages
are not already prepared, so it needs network access. The Manager can prepare
the native bundle ahead of time; see [dependency discovery](docs/dependencies.md).
For `engine-project-build` and `engine-sample-build`, glTF, Box2D, Bullet, and
FFmpeg are selected from scene nodes when possible; explicit `--engine-option`
values take precedence. Native Engine tests and examples are opt-in.

## Build a project with the Workbench

The CLI uses `proteus ACTION PLATFORM`. These commands configure, build and install a trusted native CMake project. `proteus port-plan wiiu --name libpng` prints the catalog dependency order and cache inputs without fetching or running recipe code. `proteus port-lock wiiu --name libpng --lockfile build/portlibs-wiiu.lock.json` writes the same resolved inputs as a versioned lockfile and refuses to overwrite an existing file; `proteus port-lock-check wiiu --lockfile build/portlibs-wiiu.lock.json` checks that its catalog, ABI, toolchain, and profile inputs still match. `proteus port-check vita --name sdl2` checks catalog-declared SDK package files under the selected SDK root; it does not link a consumer. `proteus port-build-cmake linux --name local-lib --port-source /path/to/source` builds an explicitly supplied CMake project out of tree and stages its install under the workspace; it does not fetch catalog source. `proteus port-promote linux --name local-lib` promotes that validated stage into the Proteus-managed platform prefix, with a package ownership record and collision checks. `proteus port-uninstall linux --name local-lib` removes only files recorded by that package's Proteus prefix ownership manifest and, for newly promoted packages, refuses to remove content whose SHA-256 changed after promotion. These operations never write into vendor SDK directories. Use `--mode source` to choose a source recipe, or `--mode sdk-package` to select an SDK package entry.

```sh
proteus configure linux --name mylib --source /absolute/path/to/mylib
proteus build linux --name mylib
proteus install linux --name mylib
proteus list-installed linux
```

In **Managers → SDK Manager → SDK Install / Updates**, use **Plan native dependencies** to inspect the pinned desktop development bundle, then **Prepare Engine environment…** to explicitly fetch/build it. This uses the host compiler even when a console SDK is selected. Console SDK installs use the selected provider and source revision or HTTPS archive URL/SHA256; the Manager's confirmation runs only the reviewed recipe. PS3DEV currently offers reviewed release archives while its multi-repository source build remains manual. NXDK, LibXenon, and VitaSDK have pinned source-recipe flows. ReXGlue is a separate host-side Xbox 360 recompilation tool, not a LibXenon toolchain.

In the GUI, the **Project Editor** is the primary workspace. Its target picker includes Linux, Android, Wii, Wii U, and PS3; Android APK creation has additional Gradle/SDK requirements. The **Project** menu builds Engine, project, or both. **Build & Export…** opens a separate window with its own SDK selector and full-width build/export actions. **Build & Run** configures, builds, and launches the `proteus_app` target for native Linux only. Console builds are exported for launch on their device. **Clear Engine CMake Cache** and **Clear Project CMake Cache** ask for confirmation, then remove that target's generated build directory so its next build configures and compiles again; source, installed Engine files, and SDKs are preserved. While an operation is running, project actions and SDK selection are disabled and the active operation appears in the editor. **Stage Project to Proteus Prefix** installs files into the selected target's Proteus workspace prefix; it is not a console package installer. Use **Managers → SDK Manager** for SDK selection, installation, updates, and DevkitPro operations, or **Managers → Portlibs** for installed-package inventory and recipe catalog. Portlib source rebuilding is not yet implemented. SDK status turns green only after the C/C++ compile, link, and architecture probe passes. In **SDK Install / Updates**, each SDK has a manifest-backed **Website** link. PSPDEV also has a host-aware **Download latest verified release** action, which caches a GitHub archive after its published SHA256 is checked; extraction is a separate confirmed install into the workspace's `sdks/` folder. VitaSDK follows its signed-channel bootstrap/update flow. **Window → Restore Default Layout** resets the editor docks; custom dock positions persist in the user config folder (`$XDG_CONFIG_HOME/proteus/editor.ini`, or `~/.config/proteus/editor.ini`). Layout settings stay out of project directories. The new-project setup fills the editor work area. The **Debug** menu shows diagnostics and output. Setup links are maintained in [sdk_manifest.json](recipes/sdk_manifest.json), with additional guidance in [SDK management](docs/platforms/sdk-management.md). For cross builds, discover the SDK with `proteus discover wiiu` or save a profile with explicit `--sdk` and `--toolchain` paths. Use `proteus sdk-verify wiiu` for a separate C/C++ compile-and-link probe.

See the [Workbench UI audit](docs/workbench-ui.md) for the layout and settings changes and the remaining editor UX work.

The default workspace is `~/.local/proteus`. Set `PROTEUS_WORKSPACE` to choose another location. The manager uses `_build/<platform>/<project>/<configuration>` under that workspace and `platforms/<platform>` for Proteus-managed installs. Existing SDK portlibs (such as `DEVKITPRO/portlibs/wiiu` or `NXDK/portlibs`) are searched first; the Proteus prefix is appended afterward. `PROTEUS_TARGET_ROOT` overrides the manager's parent directory for target prefixes. Use a fresh build directory when changing SDK, compiler, target, or ABI, and a separate workspace or target root for incompatible prefix identities. The install inventory tracks files listed by CMake's install manifest. Transactional package ownership and rollback are planned.

SDK acquisition and build commands run with your user privileges. Review imported CMake projects and recipes before execution, and keep credentials out of URLs, options and profile environments. Archive acquisition requires curl and bsdtar. SDK recipe and release operations use Python 3.9 or newer. Explicit devkitPro package mutations use dkp-pacman and pkexec.

Use `sdk-plan PLATFORM` to review the provider workflow. The nxdk, VitaSDK, and LibXenon source recipes require a reviewed full commit SHA passed via `--revision`. For supported GitHub release providers, `sdk-auto-plan PLATFORM` previews a host-matched archive and published SHA256. `sdk-auto-install` requires the exact reviewed `--url` and `--sha256`. Failed installations remain available for inspection. Managed Git checkouts support explicit fast-forward updates. Archive replacements require a fresh destination.

## Use the toolchain directly

Pass the source-checkout entry point to an independent CMake project. This path requires the corresponding target SDK for cross compilation.

```sh
cmake -S /path/to/project -B build/wiiu-project \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/proteus/cmake/toolchains/Proteus.cmake \
  -DPROTEUS_PLATFORM=wiiu \
  -DPROTEUS_WORKSPACE=/path/to/workspace \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/wiiu-project --parallel 2
```

The standalone Toolchain project can be installed without the Manager or Engine:

```sh
cmake -S proteus-toolchain -B build/proteus-toolchain \
  -DCMAKE_INSTALL_PREFIX="$HOME/.local/proteus-toolchain"
cmake --build build/proteus-toolchain
cmake --install build/proteus-toolchain
```

Use `<prefix>/share/proteus-toolchain/toolchains/Proteus.cmake` as the installed
dispatcher. The legacy `InstallToolchain.cmake` script and Workbench
`toolchain-install` command remain available during the repository split.

## Build and consume Proteus Engine

```sh
cmake -S engine -B build/engine-linux -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/engine-linux --parallel 2
ctest --test-dir build/engine-linux --output-on-failure
cmake --install build/engine-linux --prefix "$PWD/build/engine-install"
```

Configure consumers with `-DCMAKE_PREFIX_PATH=/path/to/engine-install`, then use `find_package(ProteusEngine CONFIG REQUIRED)` and link `Proteus::proteus-engine`. Native SDL2 and raylib support uses the fetched host dependencies alongside the installed Engine package. Keep the host prefix available when moving the Engine install. Cross builds use the selected target's dependencies. The [SDL2 window](templates/sdl2-window) and [Engine game testbed](templates/proteus-game-testbed) show both workflows.

Engine-only presets live beside the Engine project so they cannot accidentally configure the Manager root project. Run `cmake --list-presets` from `engine/`, then `cmake --preset <target>` and `cmake --build --preset <target>`. The presets use the public Proteus dispatcher, explicit platform IDs, per-target binary directories under `build/engine/`, and a workspace-local overlay. Wii/GameCube presets enable GX geometry; Wii U enables GX2; PS3 enables RSX. These graphics targets remain compile/link experiments until target execution and image output are verified. Set SDK environment variables before configuring; use a fresh preset binary directory if changing SDK or ABI. The presets keep optional glTF enabled by default, so a fresh build needs access to the pinned cgltf source or a local `PROTEUS_CGLTF_SOURCE_DIR` checkout.

See [console rendering layers](docs/console-rendering.md) for the SDL2 2D/basic 3D geometry bridge, raylib port, target-side ImGui, and native GX, GX2, and RSX clear adapters. The SDL 3D path uses painter-order sorting and has no depth buffer. The runtime provides Proteus-owned Godot-inspired value types and a component-ready Node hierarchy with SDL2 `TextureRect`/`Button` UI; the testbed's `--menu` sample constructs a main menu in C++. `AudioStreamPlayer` supports WAV through queued SDL2 and optional MP3/mixer playback. Controller/GamePad output routes can be authored, but non-main routes report unsupported until native backends exist. `VideoStreamPlayer` is synchronous, optional FFmpeg playback, unavailable on the current console profiles. The Editor inspector exposes numeric position/size, normalized anchors, pixel offsets, custom minimum size, project-relative TextureRect image selection, and aspect/stretch modes. The Engine loads bounded `.scene.json` documents when the scene JSON target is built. The testbed's default and `--menu` paths read `scenes/main.scene.json`. See [runtime scene and UI](docs/runtime-scene-ui.md), the [console video strategy](docs/video-media-strategy.md), and the [input/output roadmap](docs/engine-input-roadmap.md). For a new project, run `proteus --init` in an empty directory; `proteus-gui` opens the project setup form when launched in an empty directory and loads an existing `proteus.project` when present. The Project Editor is the primary screen, with dockable Project Files and Scene Tree on the left, Viewport and collapsible Output in the center, and Node Inspector on the right. The Scene menu creates/saves Proteus scene documents with `Node`, `Node2D`, `Node3D`, or `Control` roots; child node names and types can be edited in the tree and inspector. The target picker includes Linux, Wii, Wii U, and PS3, which have recorded compile/link probes. The **Project** menu builds Engine, project, or both. SDK Manager and Portlibs are separate secondary screens. Portlib builds accept explicit local source trees; manifest-selected source revisions now provide validated CMake options and provenance, while fetch automation and automatic patch-and-build orchestration remain incomplete. Dear ImGui's pinned docking build powers movable and resizable panes. See [ProteusSDK projects](docs/proteussdk-projects.md), the [Editor roadmap](docs/editor-roadmap.md), and [PLANS.md](PLANS.md). Original Proteus code is available under the [MIT license](LICENSE). Fetched dependencies retain their upstream licenses.

The Proteus game testbed is a directly openable `proteus.project` sample. It bundles a refreshed red/charcoal/ivory mascot, an animated 4×4 platformer atlas, original PCM music and jump cues, licensed DejaVu Sans and Sans Mono fonts, OBJ and textured glTF models, JSON data, and a scene descriptor. Its `--menu` path loads Proteus `Control`, `TextureRect`, `Label`, `LineEdit`, `Button`, `CheckBox`, and `AudioStreamPlayer` nodes. Scene JSON stores validated Button, CheckBox, and LineEdit signal connections to named C++ methods; the sample binds Start, Exit, player-name submission, and a Music enabled CheckBox through that path. Linux dummy-driver smoke runs load the scene, display the UI, and start WAV playback. The Engine-backed Project Editor now loads the saved scene into a live 2D NodeUI viewport and supports project-relative resource browsing, TextureRect Quick Select, ColorRect RGBA editing, and scene Undo/Redo. The ImGui Workbench has its own project browser, asset picker, Quick Select, ColorRect Inspector, and custom scene preview; rendering decoded textures there and using the Engine renderer in that frontend remain follow-up work. FileDialog, richer container controls, script methods, a 3D Editor viewport, and a full runtime Editor workflow remain open. The Engine includes a pinned cgltf importer for static glTF/GLB meshes; the importer and sample compile/link on Linux, Wii, Wii U, and PS3. Android arm64 Engine and `libmain.so` sample targets compile with NDK r30; an APK has not been packaged. Console binaries have not been run on hardware. SDL geometry clips triangles, then painter-sorts them; it still has no depth buffer. See [sample assets and run instructions](templates/proteus-game-testbed/README.md) and the [Android APK template](templates/android-apk).

The Project menu includes **Export Project…** for launcher folders, platform packages, and Linux desktop folders. Current adapters stage Wii/GameCube DOL folders, Wii U ELF Homebrew Launcher folders (RPX/WUHB only when the build emits RPX), PS3 SELF or homebrew PKG outputs when the selected SDK contains the required tools, and a Linux executable folder. Android has a Gradle debug APK template for the bundled sample; the host still needs Gradle, Android SDK platform 35, and SDL2 Android Java sources before APK export can be verified. Wii WAD and Wii U WUP installers are not yet supported. See [console export formats](docs/platforms/console-exports.md) and [build profiles](docs/platforms/build-profiles.md).

ProteusSDK's initial per-target build profile templates for Linux, Android, Wii U, and PS3 are in [build_profiles.json](templates/proteussdk/build_profiles.json), with their current limits and Godot export gate described in [build profiles](docs/platforms/build-profiles.md). The profile file is a template proposal; the Workbench does not consume it yet.

Parser and asset dependency availability varies by SDK. The [file-format dependency plan](docs/file-format-dependencies.md) records the local JSON/XML/glTF findings, planned INI support, per-target acceptance evidence, and the post-alpha Godot source/shader investigation. Engine scene JSON now prefers a target JsonCpp package and otherwise fetches pinned JsonCpp 1.9.6 during Engine configuration into `_deps`; offline source override is supported. XML, INI, and all Godot source integration remain unimplemented.

See the [platform media and rendering compatibility chart](docs/compatibility/platform-media.md) for the current evidence by platform. It distinguishes compile/link results from actual runtime decoding, playback, input, and display tests. The [Xbox 360 development paths](docs/platforms/xbox360.md) compare LibXenon, XSDK, and OXDK and track the SDL2 2.32.x investigation separately from original Xbox NXDK.
