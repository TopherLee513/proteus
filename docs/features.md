# Proteus ecosystem: features and direction

Proteus brings target SDK discovery, CMake cross-build setup, reusable runtime
bridges, and build evidence together in one open development ecosystem. It is
designed to make console and mobile homebrew projects approachable without
making the host Workbench a dependency of the target executable.

## What Proteus offers

- **One toolchain entry point.** The Proteus CMake dispatcher selects an
  explicit platform profile, discovers SDK environment variables, uses the
  SDK's own toolchain where available, and keeps each target's build directory
  and managed dependency prefix separate.
- **An SDK-aware Workbench.** The CLI and GUI discover and validate SDKs,
  configure CMake projects, show build output, and track installed portlibs.
  SDK presence, compiler/linker checks, builds, packages, and hardware runs are
  reported as distinct states.
- **Build-only or Engine-enabled projects.** External CMake projects can use
  the toolchain without linking Proteus Engine. Projects that want the runtime
  can opt into its portable C ABI, SDL2 support layer, input and audio
  adapters, scene types, and rendering backends.
- **Console graphics experiments with real compile/link evidence.** The
  repository has GX fixed-function adapters for GameCube/Wii, GX2 adapters for
  Wii U, and RSX adapters for PS3. Linux also has OpenGL and Vulkan reference
  paths. Console output and hardware behavior are clearly marked separately
  from cross-compilation results.
- **A growing cross-platform dependency base.** Proteus has source-build and
  consumer-link evidence for libraries including cgltf, Lua, Box2D, and Bullet
  across selected targets. Recipes retain upstream identity and platform
  constraints; they do not imply blanket compatibility or redistribution
  rights.
- **A concrete starter project.** The Proteus testbed combines a window,
  sample artwork, sound, font, JSON, OBJ/glTF assets, and Engine scene data.
  The Editor can initialize and build Proteus projects and stage supported
  homebrew artifacts.
- **A roadmap that keeps limitations visible.** SDL2, graphics, input, audio,
  export, and packaging status is tracked by platform and verification stage.
  A successful archive build is not presented as a working game or device
  feature.

## Verified platform highlights

These are Proteus build results recorded in the repository, not claims that
Proteus was the first project ever to build the named software for a console.
For “first-ever” claims, we would need a historical search and attributable
prior-art evidence. The stronger claim we can make today is that the listed
Proteus configurations have recorded compile/link evidence in this workspace
and that their limits are documented. The SDL2 2.32.10 OGC patch is now
preserved in [the experimental patch set](../recipes/patches/README.md), but
the Portlibs Manager cannot yet run staged source recipes and the installed
SDK packages remain unchanged. The new `proteus port-prepare` action resolves
and applies a recipe's patch series to a disposable workspace copy; compiling,
staging, and promoting manifest-selected source recipes is still a separate
workflow step.

| Platform | Current examples of Proteus evidence | Still unverified |
| --- | --- | --- |
| Linux | Workbench and Engine; independent consumers; sample asset loading; OpenGL/Vulkan offscreen checks | Broader renderer and game compatibility |
| GameCube | GX rendering adapters, Engine libraries, Lua/Box2D/Bullet consumers; isolated SDL2 2.32.10 OGC build and `SDL_RenderGeometry` consumer link | Runtime, rendered output, and hardware behavior |
| Wii | GX rendering adapters, Engine/testbed and portlib consumers; isolated SDL2 2.32.10 OGC build and `SDL_RenderGeometry` consumer link | Runtime, rendered output, and hardware behavior |
| Wii U | GX2 geometry/UI, GamePad viewport interfaces, Engine/testbed and portlib consumers; SDK SDL2 2.32.10 | GX2 pixels, device input/audio behavior, and package launch |
| PS3 | RSX geometry/shader and ImGui compile/link paths, Engine/testbed and portlib consumers; Proteus-patched SDL2 2.0.18 and 2.32.10 builds link independent `SDL_RenderGeometry` consumers as PPU ELFs | SDK SDL2 remains 2.0.13. `PROTEUS_SDL2_PROVIDER=auto` selects a staged overlay SDL2 2.0.18+ when the SDK package is older; `sdk` and `overlay` force either package. Geometry pixels, RSX output, and hardware behavior are unverified |
| Android arm64 | NDK builds and independent native consumers for selected Engine/media libraries | Complete APK export and device execution |
| Original Xbox (NXDK) | Proteus-dispatched C and C++ executable link probes with isolated LLD and a workspace C++ runtime overlay | Full SDL-backed Engine build and Xbox execution |

See [platform status](platforms/status.md) and the dated
[verification record](verification.md) for versions, commands, caveats, and
the distinction between configured, compiled, linked, packaged, and run.
Experimental wrappers such as Xbox 360/LibXenon, PSP, Vita, PS4, and other
listed platforms do not inherit the results above.

## Community homebrew library: a possible next step

Proteus may grow a community catalog of open-source homebrew applications,
development tools, and maintained forks that have been built or updated with
Proteus. Each entry should identify its upstream project, exact source
revision, license, patch set, build evidence, target SDK, and redistribution
conditions. Proprietary SDKs and restricted console files would remain outside
the catalog; a recipe or successful build would not by itself grant permission
to redistribute an app or its assets.

The ecosystem could also include optional console companion applications.
One direction is a local-network connection from a running Proteus app or
companion to the SDK Manager for runtime diagnostics and performance data,
followed later by explicit file transfer or installation workflows. Those
features are **planned**, not implemented: they need a documented protocol,
pairing and access controls, console-specific transport support, and explicit
user approval before a device is changed.

The staged design and acceptance gates are documented in the
[Proteus Companion and Debugger plan](companion-app.md). Wii Remote button,
extension, gravity/orientation and IR snapshots are available through the
current adapter, but gesture recognition and general Bluetooth device pairing
are not implemented.

## AI and human contribution disclosure

Proteus is an owner-directed project by Topher Lee, developed with assistance
from **OpenAI Codex**, an AI coding assistant. AI assistance has been used for
code changes, porting investigations, build/compile-link probes, and
documentation. The project owner sets priorities and chooses the intended
platforms and workflows; this repository's commits, source licenses, and
verification records remain the authoritative history of the work. AI
assistance is not a substitute for upstream attribution, license review,
hardware validation, or human decisions about releases and redistribution.

Proteus's original code is licensed under the [MIT License](../LICENSE).
Fetched or incorporated third-party components retain their own licenses and
notices.

The boot-splash concept in [`resources/branding`](../resources/branding/) was
generated with AI assistance from the existing Simple Sample mascot; runtime
splash display and native binary icon embedding remain unfinished.
