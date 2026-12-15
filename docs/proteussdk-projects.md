# ProteusSDK projects and scenes

This document records the current ProteusSDK project bootstrap and scene
builder. The manifest parser, CLI initializer, project creation screen, and
dockable Editor workspace are implemented. The Editor can create and save
Proteus scene documents, choose one of four root types, add child nodes,
rename and change their types, reorder and reparent nodes, undo/redo edits, and
reopen the tree. Runtime
scene instantiation and viewport rendering remain unimplemented. The workflow
is inspired by Godot; this is not Godot project, scene, or API compatibility.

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
source. The generated `src/main.cpp` loads the scene automatically when the
optional scene JSON, SDL UI, image, and font targets are installed. In that configuration,
the generated app loads and renders the initializer's `Control`, `TextureRect`,
`AudioStreamPlayer`, `Label`, and `Button` scene and starts its first autoplay
audio node. Otherwise it builds the SDL asset fallback. The Linux generated
project path is smoke-tested. Its loop maps SDL keyboard, mouse/touch,
GameController, and joystick events through the Engine's shared SDL event
translator into SceneTree dispatch; Start reports activation and Exit closes
the app. Synthetic keyboard, pointer, touch, and controller translation tests
pass, alongside SceneTree dispatch tests. The complete generated app loop has
not yet been driven with synthetic or physical events. Android APK assets and
console input remain unverified.

## Scene and node model

Scenes are separate versioned documents referenced by `main_scene`. Schema
version 1 is documented in [`schemas/proteus.scene.schema.json`](../schemas/proteus.scene.schema.json).
The Workbench parses, validates, creates, and saves this document format. The
current Editor Scene menu creates a scene with a `Node`, `Node2D`, `Node3D`, or
`Control` root; Scene Tree adds child nodes, and Node Inspector edits each
node's type and name. The Inspector also edits numeric UI position/size,
normalized anchors, pixel offsets and minimum size; it has a project-relative
TextureRect image picker and aspect/stretch modes, Button text, and audio/video
stream paths plus autoplay/loop flags. AudioStreamPlayer has explicit main,
controller, Wii Remote, and Wii U GamePad route metadata; non-main routes are
not yet backed by device audio APIs.
Scene files remain plain text JSON under the project
root. A save writes through a temporary file and rename. The current editor
model supports string node properties and preserves them when saving, but it
does not yet render them in the Editor viewport. Scene version 1 includes
optional UUID node IDs; the Editor generates and persists IDs, upgrades legacy
ID-less files when saved, and preserves IDs across hierarchy moves. Runtime
loading carries IDs as `Node::editor_id`. The format still lacks transforms for
all node classes, ownership metadata, signal connections, and a resource
importer. It contains a parent/child tree and string resource references. The
initial root choices are:

| Root type | Intended role |
| --- | --- |
| `Node` | Empty/general-purpose scene root |
| `Node2D` | 2D world and sprite hierarchy |
| `Node3D` | 3D world and spatial hierarchy |
| `Control` | UI layout and interaction hierarchy |

The current schema/editor can store `TextureRect`, `AudioStreamPlayer`,
`VideoStreamPlayer`, `Button`, and `WiiUGamePadViewport` children with string
resource properties. Non-Wii-U export staging removes Wii U-only viewport
subtrees; Wii U export preserves them. Runtime DRC rendering is not yet
implemented.
The C++ runtime now implements `TextureRect`, `Button`, and `Label` rendering
through `Proteus::proteus-ui-sdl2`, plus stream-player data/APIs with
target-dependent playback. Label and button text require SDL2_ttf and a font
selected by the application. Other editor node names such as `Sprite2D`,
camera, and light remain document-only until a matching runtime capability
exists. Texture, image,
audio, and model files are resources referenced by nodes; a texture resource is
not necessarily a scene-tree node. Keep node types and resource types distinct
in the schema, and reject required unsupported types during export.

Before the scene format becomes stable, specify ownership and destruction,+lifecycle order, transforms and coordinate conventions, input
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
The file-by-file reuse, format dependency, per-SDK reject, and shader compiler
plan is tracked in [file-format-dependencies.md](file-format-dependencies.md).

## Implementation sequence

1. Stabilize manifest compatibility and migration rules; extend parser/path tests.
2. Add bounded project discovery, CLI JSON output, and project browser.
3. Add save/reload, creation templates, asset indexing, and build profiles in
   the Editor while keeping SDK/portlib managers as separate tools.
4. Define the runtime node lifecycle and stable IDs, transforms, resource
   ownership, and serialization migration rules.
5. Add Engine-side scene loading and instantiate `Node`, `Node2D`, `Node3D`, and
   `Control`; keep the host Editor document model independent from target SDKs.
6. Add sprite/texture and audio resource nodes, rendered scene previews,
   hierarchy operations, resource inspectors, undo/redo, and target evidence.

Each node/resource type must be tested on Linux first and marked per-target as
configured, compiled, linked, packaged, emulator-tested, or hardware-tested.
Do not present a type as supported on a console merely because the generic
scene parser compiles there.
