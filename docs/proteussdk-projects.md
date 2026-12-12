# ProteusSDK projects and scenes

This document records the proposed project model for ProteusSDK. The project
browser, manifest parser, scene format, and node editor are not implemented
yet. The format below is an initial contract for implementation review, not a
claim of Godot project compatibility.

## Project discovery

A project is a directory with a `project.proteus` JSON file at its root.
ProteusSDK scans selected project roots and lists directories whose manifest
parses and uses a supported `schema_version`. It should show invalid manifests
with a useful diagnostic instead of silently hiding them. Discovery should be
bounded to the selected folder and should ignore hidden folders by default.

The manifest stores portable project identity and entry points. It must not
store absolute SDK/compiler paths, credentials, generated build directories,
or per-user layout state. SDK choice and build options are selected in the
Workbench and recorded in build provenance; optional local editor state belongs
in an ignored user file.

## Initial manifest shape

```json
{
  "schema_version": 1,
  "project": {
    "name": "Example Game",
    "engine": "proteus",
    "engine_version": "0.1.0",
    "main_scene": "scenes/main.scene.json"
  },
  "assets": {
    "roots": ["assets"]
  }
}
```

The parser should reject duplicate/invalid required fields and preserve unknown
fields only when the schema policy explicitly allows forward-compatible
extensions. Paths are project-relative, normalized, and prevented from
escaping the project root. Resource IDs should be stable across moves when
possible; imported/cache artifacts are regenerable and excluded from source
control unless explicitly requested.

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

1. Approve and validate the JSON schema and path rules; add parser tests.
2. Add project discovery to shared Workbench services and expose it in CLI JSON.
3. Add a project browser and create/open flow in the GUI; keep SDK operations in
   SDK Manager mode.
4. Add scene document parsing and a runtime-loadable empty `Node` scene.
5. Add `Node2D`, `Node3D`, and `Control` roots, then sprite/texture and audio
   nodes with portable sample projects.
6. Add editor inspectors, hierarchy editing, resource previews, undo/redo,
   save/reopen tests, and target build profiles.

Each node/resource type must be tested on Linux first and marked per-target as
configured, compiled, linked, packaged, emulator-tested, or hardware-tested.
Do not present a type as supported on a console merely because the generic
scene parser compiles there.
