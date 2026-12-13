# ProteusSDK projects and scenes

This document records the current ProteusSDK project bootstrap and the next
editor milestones. The manifest parser, CLI initializer, project creation
screen, and initial dockable Editor workspace are implemented as an early
preview. A full project browser, scene loader, viewport renderer, and node editor are not
implemented. Similar workflows are inspired by Godot; this is not a claim of
Godot project, scene, or API compatibility.

## Project discovery

A project is a directory with a `proteus.project` JSON file at its root. Running
`proteus --init` in an empty directory creates the manifest and a small CMake
C++ application. Launching `proteus-gui` from a directory without a manifest
opens the project metadata form. A valid manifest opens the Editor workspace; an
invalid one displays its parse/validation diagnostic and offers a metadata
repair action. The initial Editor shows project files, metadata, a starter
scene tree, target SDK status, build controls, and logs. Its viewport is a
placeholder until Proteus scene loading and rendering exist. The Editor
windows can be moved, resized, docked, tabbed, and hidden from the Window menu;
the Output window can be closed to reclaim its space. Project Settings and
Build Settings open in separate windows. Dock layout is stored under the
Proteus workspace and is not part of the portable project manifest.

The future project browser should scan only user-selected roots and list
directories with supported manifests. It must show invalid manifests with
actionable diagnostics rather than silently hiding them. Discovery should be
bounded to the selected folder and ignore hidden folders by default.

The manifest stores portable project identity and entry points. It must not
store absolute SDK/compiler paths, credentials, generated build directories,
or per-user layout state. SDK choice and build options are selected in the
Workbench and recorded in build provenance; optional local editor state belongs
in an ignored user file.

## Version 1 manifest

```json
{
  "schema_version": 1,
  "project": {
    "title": "Example Game",
    "description": "A portable game made with Proteus Engine.",
    "version": "0.1.0",
    "author": "",
    "license": "MIT",
    "type": "game",
    "engine": "ProteusEngine",
    "engine_version": "0.0.9",
    "language": "C++17",
    "entry_point": "src/main.cpp",
    "main_scene": "scenes/main.scene.json"
  },
  "assets": {
    "roots": ["assets"]
  },
  "build": {
    "system": "CMake",
    "target": "proteus_app",
    "default_configuration": "Release"
  }
}
```

The reference schema is [`schemas/proteus.project.schema.json`](../schemas/proteus.project.schema.json).
The parser currently requires schema version 1, required project strings, a
supported project type, at least one asset root, and relative entry-point,
scene, and asset paths that do not escape the project root. Machine-specific
SDK/compiler paths, credentials, generated build directories, and GUI layout
state do not belong in the manifest. Build profiles are selected separately
for each target. Unknown-field migration policy remains to be finalized before
the format is declared stable.

The initializer generates `CMakeLists.txt`, `src/main.cpp`,
`scenes/main.scene.json`, and an `assets/` directory. The CMake target links
`Proteus::proteus-engine`; build it with `proteus engine-project-build linux
--name proteus-app --source <project-root>` after reviewing the generated
source. The starter scene is only a document scaffold; the runtime does not
load it yet.

## Scene and node model

Scenes are separate versioned documents referenced by `main_scene`. They
contain a parent/child tree and resource references. The initial root choices
are:

| Root type | Intended role |
| --- | --- |
| `Node` | Empty/general-purpose scene root |
| `Node2D` | 2D world and sprite hierarchy |
| `Node3D` | 3D world and spatial hierarchy |
| `Control` | UI layout and interaction hierarchy |

Likely child types include `Sprite2D`, `Texture2D` resource references,
`AudioStreamPlayer`, and later mesh, camera, light, and UI controls. Texture,
image, audio, and model files are resources referenced by nodes; a texture
resource is not necessarily a scene-tree node. Keep node types and resource
types distinct in the schema.

Before the scene format becomes stable, specify node identity, ownership and
destruction, lifecycle order, transforms and coordinate conventions, input
propagation, serialization defaults, resource import settings, and unknown
node handling. Scenes should be loadable without the editor, and missing
optional resources should produce actionable errors. Build/export settings
must be separable from scene data so one project can target multiple SDKs.

## Godot relationship

Proteus may use familiar Node/Scene concepts, but Proteus node classes,
metadata, serialization and runtime are Proteus-owned. Do not promise direct
loading of `.godot` projects or Godot scenes. Godot project import, godot-cpp,
platform OS/display/audio/input adapters, export templates and console
packaging remain downstream of the Proteus Runtime and Workbench alpha gates.

## Implementation sequence

1. Stabilize manifest compatibility and migration rules; extend parser/path tests.
2. Add bounded project discovery, CLI JSON output, and project browser.
3. Add save/reload, creation templates, asset indexing, and build profiles in
   the Editor while keeping SDK/portlib managers as separate tools.
4. Add scene document parsing and a runtime-loadable empty `Node` scene.
5. Add `Node2D`, `Node3D`, and `Control` roots, then sprite/texture and audio
   nodes with portable sample projects.
6. Add rendered scene previews, hierarchy editing, resource inspectors,
   undo/redo, save/reopen tests, and target build profiles.

Each node/resource type must be tested on Linux first and marked per-target as
configured, compiled, linked, packaged, emulator-tested, or hardware-tested.
Do not present a type as supported on a console merely because the generic
scene parser compiles there.
