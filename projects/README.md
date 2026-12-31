# Engine-backed Proteus projects

This directory contains standalone applications built on Proteus Engine. Each
project has its own `proteus.project`, CMake target, and resource folder; it
does not become part of the Engine library.

| Project | Purpose | Build target |
| --- | --- | --- |
| [`project-manager/`](project-manager/README.md) | Engine-rendered project library and early NodeUI scene editor | `proteus-project-manager` |
| [`proteus-companion-wii/`](proteus-companion-wii/README.md) | Wii system/network diagnostics screen and DOL app | `proteus-companion-wii` / `proteus-companion-wii-dol` |
| [`../templates/proteus-game-testbed/`](../templates/proteus-game-testbed/README.md) | User-facing Simple Sample, asset/runtime probe, and platformer slice | `proteus_app` / `proteus_game_testbed` |

The Simple Sample is the canonical starter project. It owns its authored
`scenes/main.scene.json`, grouped assets, and runtime entry point. The Project
Manager is a separate application that opens a project in place and previews
that same serialized scene through Engine NodeUI. The source scene remains the
build input; Editor changes are saved back to it before the project's CMake
target is built.

## Build the Engine-backed GUI

Install the matching native Engine package first. The root preset then builds
the Engine-backed Project Manager GUI and CLI, with the Workbench ImGui GUI
disabled:

```sh
cmake --preset host-engine-gui
cmake --build --preset host-engine-gui
ctest --test-dir build/proteus-engine-gui --output-on-failure
```

The CLI remains enabled because several root CTests invoke it. The preset
expects `ProteusEngine_DIR` at
`build/proteus-workspace/platforms/linux/lib/cmake/ProteusEngine`. Build the
Engine into that workspace with the Workbench or install the Engine CMake
project there before configuring the preset. `host-gui` builds the separate
ImGui Workbench frontend; it is not the Engine-backed GUI.

## Current boundary

The Project Manager and Editor use Engine NodeUI for their own host window and
render the selected project's NodeUI scene in the center viewport. Host
project/build services still come from `Proteus::manager`; those services are
not target-runtime dependencies. The viewport supports scene-tree selection,
Inspector edits, direct drag/resize, basic node insertion/removal, and saved
scene changes. It is an early 2D editor surface, not a full Godot editor or a
3D scene viewport.
