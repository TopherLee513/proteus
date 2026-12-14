# Proteus

Proteus is an engine-independent C/C++ portability project. The Workbench manages SDK profiles and builds CMake projects. The standalone toolchain selects target SDKs and dependency roots. Proteus Engine provides a small portable C API and SDL2 support libraries for applications that opt in.

**Status:** v0.0.9 development preview. Linux is the reference host. Console wrappers and SDK recipes are experimental. See the [platform status](docs/platforms/status.md), [verification record](docs/verification.md), and [alpha gates](MILESTONES.md).

## Build the Workbench on Linux

Use CMake 3.21 or newer, Ninja, Git, C and C++17 compilers, pkg-config, and OpenGL development headers. SDK architecture probes also use the `file` command. For a graphical Workbench, install the development headers for your SDL video backend. On Debian or Ubuntu, a typical X11 build environment includes `build-essential cmake ninja-build git pkg-config file libgl1-mesa-dev libx11-dev libxext-dev`.

The first configure fetches and builds the host dependency bundle into `build/host-deps`. The CLI and GUI presets share this bundle with native Engine builds. Subsequent builds can reuse a complete prefix. See [dependency discovery](docs/dependencies.md) for details.

```sh
cmake --preset host-cli
cmake --build --preset host-cli
ctest --test-dir build/proteus-cli --output-on-failure
./build/proteus-cli/manager/cli/proteus sdk-list linux
```

Build the desktop UI with `cmake --preset host-gui` and `cmake --build --preset host-gui`, then launch `./build/proteus-gui/manager/gui/proteus-gui`. The default renderer is SDLRenderer2, with a software fallback. Use the `host-gui-opengl` configure and build presets for OpenGL3.

Install the manager with `cmake --install build/proteus-gui --prefix "$HOME/.local"`. This installs the CLI/GUI plus the engine, toolchain, recipes, host dependency recipes, templates, and schemas under `share/proteus`; the application locates this data next to its executable, so the source checkout can be moved or removed. Set `PROTEUS_DATA_DIR` to override the resource directory. The workspace remains user-owned at `~/.local/proteus` by default, or at `PROTEUS_WORKSPACE` when set. The first native Engine build may download and compile its pinned host dependencies into the workspace cache.

## Build a project with the Workbench

The CLI uses `proteus ACTION PLATFORM`. These commands configure, build and install a trusted native CMake project.

```sh
proteus configure linux --name mylib --source /absolute/path/to/mylib
proteus build linux --name mylib
proteus install linux --name mylib
proteus list-installed linux
```

In the GUI, the **Project Editor** is the primary workspace. Its target picker is limited to Linux, Wii, Wii U, and PS3; the **Project** menu builds Engine, project, or both. **Build & Export…** opens a separate window with its own SDK selector and full-width build/export actions. **Build & Run** configures, builds, and launches the `proteus_app` target for native Linux only. Console builds are exported for launch on their device. **Clear Engine CMake Cache** and **Clear Project CMake Cache** ask for confirmation, then remove that target's generated build directory so its next build configures and compiles again; source, installed Engine files, and SDKs are preserved. While an operation is running, project actions and SDK selection are disabled and the active operation appears in the editor. **Stage Project to Proteus Prefix** installs files into the selected target's Proteus workspace prefix; it is not a console package installer. Use **Managers → SDK Manager** for SDK selection, installation, updates, and DevkitPro operations, or **Managers → Portlibs** for installed-package inventory and recipe catalog. Portlib source rebuilding is not yet implemented. SDK status turns green only after the C/C++ compile, link, and architecture probe passes. **Window → Restore Default Layout** resets the editor docks; custom dock positions persist in the user config folder (`$XDG_CONFIG_HOME/proteus/editor.ini`, or `~/.config/proteus/editor.ini`). Layout settings stay out of project directories. The new-project setup fills the editor work area. The **Debug** menu shows diagnostics and output. Setup links are maintained in [sdk_manifest.json](recipes/sdk_manifest.json), with additional guidance in [SDK management](docs/platforms/sdk-management.md). For cross builds, discover the SDK with `proteus discover wiiu` or save a profile with explicit `--sdk` and `--toolchain` paths. Use `proteus sdk-verify wiiu` for a separate C/C++ compile-and-link probe.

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

To install a standalone copy, run `cmake -DPROTEUS_DEST=/absolute/path/to/toolchain -P proteus-toolchain/InstallToolchain.cmake` and use `<destination>/Proteus.cmake` as the toolchain file. The Workbench's `toolchain-install` command installs the dispatcher into `<workspace>/toolchain`. Both layouts keep the platform wrappers and find modules next to the entry point.

## Build and consume Proteus Engine

```sh
cmake -S engine -B build/engine-linux -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/engine-linux --parallel 2
ctest --test-dir build/engine-linux --output-on-failure
cmake --install build/engine-linux --prefix "$PWD/build/engine-install"
```

Configure consumers with `-DCMAKE_PREFIX_PATH=/path/to/engine-install`, then use `find_package(ProteusEngine CONFIG REQUIRED)` and link `Proteus::proteus-engine`. Native SDL2 and raylib support uses the fetched host dependencies alongside the installed Engine package. Keep the host prefix available when moving the Engine install. Cross builds use the selected target's dependencies. The [SDL2 window](templates/sdl2-window) and [Engine game testbed](templates/proteus-game-testbed) show both workflows.

See [console rendering layers](docs/console-rendering.md) for the SDL2 2D/basic 3D geometry bridge, raylib port, target-side ImGui, and native GX, GX2, and RSX clear adapters. The SDL 3D path uses painter-order sorting and has no depth buffer. For a new project, run `proteus --init` in an empty directory; `proteus-gui` opens the project setup form when launched in an empty directory and loads an existing `proteus.project` when present. The Project Editor is the primary screen, with a dockable Project Files and Scene Tree on the left, Viewport and collapsible Output in the center, and Node Inspector on the right. Its target picker shows Linux, Wii, Wii U, and PS3, which have recorded compile/link probes; scene preview remains a placeholder. The **Project** menu builds Engine, project, or both. SDK Manager and Portlibs are separate secondary screens. Portlib recipe builds are not implemented yet. Dear ImGui's pinned docking build powers movable and resizable panes. See [ProteusSDK projects](docs/proteussdk-projects.md), the [Editor roadmap](docs/editor-roadmap.md), and [PLANS.md](PLANS.md). Original Proteus code is available under the [MIT license](LICENSE). Fetched dependencies retain their upstream licenses.

The Proteus game testbed bundles original mascot art, a PCM WAV melody, the licensed DejaVu Sans font, JSON and embedded glTF fixtures, plus a sample scene descriptor. `proteus --init` copies these assets and creates a CMake SDL2 window/renderer starter that can display the mascot and platform/Engine text when image and font support are installed. The GUI icon is embedded as a small pixel mark. Linux dummy-driver execution exercised PNG, WAV, TTF, JSON, glTF, and rendering; Wii, Wii U, and PS3 testbed builds linked. Console output still needs emulator or hardware runs. See [sample assets and run instructions](templates/proteus-game-testbed/README.md).

The Project menu includes **Export Project…** for separate homebrew/launcher and installable-package workflows. Current adapters stage Wii/GameCube DOL folders, Wii U ELF/RPX launcher folders and WUHB bundles, and PS3 SELF or homebrew PKG outputs when the selected SDK contains the required tools. Wii WAD and Wii U WUP installers are not yet supported. See [console export formats](docs/platforms/console-exports.md).

ProteusSDK's initial per-target build profile templates for Linux, Android, Wii U, and PS3 are in [build_profiles.json](templates/proteussdk/build_profiles.json), with their current limits and Godot export gate described in [build profiles](docs/platforms/build-profiles.md). The profile file is a template proposal; the Workbench does not consume it yet.
