# NodeUI Inspector coverage

The current Workbench Inspector edits the same string properties stored in
`*.scene.json`; saving the scene therefore preserves the values used by the
runtime loader. Controls are grouped by node type rather than exposing
arbitrary backend internals. This is useful authoring coverage, but it is not
yet the complete professionally editable NodeUI system requested for the
Engine-backed Editor.

## Current authoring surface

| Node | Inspector properties | Runtime status |
| --- | --- | --- |
| Node | Name, visibility | Scene hierarchy and visibility traversal |
| Node2D | Position, scale, rotation, visibility, optional 2D box physics | Transform and optional Box2D path |
| Node3D | Position, scale, quaternion rotation, visibility, optional collider/joint | Transform and optional Bullet path |
| Control / Panel | Position, size, anchors, offsets, minimum size, visibility, enabled | SDL2 layout and input |
| TabContainer | Control layout, current page, tab height, `tab_changed` | SDL2 tabs and scene routing |
| ScrollBox | Control layout, horizontal/vertical scrolling, scrollbar visibility, wheel step, `scrolled` | SDL2 clipping, wheel scrolling, automatic scrollbar drawing |
| TextureRect | Control layout, project-relative image, aspect mode, texture filter | SDL2 image texture path |
| MeshInstance3D | 3D transform, project-relative glTF/GLB mesh, optional physics | Static glTF/GLB scene rendering |
| Camera3D | 3D transform, projection, FOV/orthographic size, near/far planes | SDL 3D camera path |
| DirectionalLight3D | 3D transform, color, energy | Basic static mesh lighting |
| Label | Control layout, text, wrapping | SDL2_ttf when available; GX2/RSX wrapping is not complete |
| Button | Control layout, text, `pressed` | SDL2 click, keyboard, and controller activation |
| CheckBox | Control layout, text, checked, `pressed`/`toggled` | SDL2 interaction |
| LineEdit | Control layout, initial text, placeholder, maximum characters, editable, text signals | SDL2 text input and UTF-8 cursor editing |
| AudioStreamPlayer | Stream path, autoplay, looping, output route | Main SDL audio route only; controller speaker routes are metadata |
| VideoStreamPlayer | Stream path, autoplay | Optional host FFmpeg path; console video is unsupported |
| WiiUGamePadViewport | Control layout, visibility, enabled | Scene routing exists; native DRC output is not implemented |

`Sprite2D` is deliberately not offered in the node picker: it has no runtime
class or renderer yet. `TextureRect` is the supported image node. A node type
should appear in the picker only after its serialized properties load and it
has an explicit backend status.

## Layout and workflow direction

Use a single visual language for Project Manager, SDK Manager, and Project
Editor: charcoal surfaces, restrained gray separators, off-white text, and dark
red actions/focus. Keep project creation as a full-frame first-run form. The
Project Manager owns the project library and opens the selected project into
the Editor; after the Editor takes over, close the Manager window. SDK Manager
is a separate manager page/subwindow reachable from the Manager and Editor,
with SDK and Portlibs as distinct pages. It is absent from Android builds.

The Editor should keep Project Files and Scene Tree in a left dock, the scene
viewport in the center, and Node Inspector on the right. Output is a collapsible
bottom dock. Selecting a node updates the Inspector; every edited property marks
the scene dirty, participates in undo/redo, and is written to the scene file.
The current ImGui Inspector implements a subset of that direction; it is not yet
the Engine-backed visual scene authoring surface.

## Remaining UI work

- Add property descriptors to node classes so the Inspector can be generated
  from the runtime type registry instead of another hand-maintained switch.
- Add validation, reset-to-default affordances, searchable resource pickers,
  and undoable property edits for every listed field.
- Make the Editor Inspector consume those descriptors, show type-specific
  groups and field help, and distinguish editable, derived, and unsupported
  properties. Add per-node default/reset behavior and keyboard-accessible
  resource selection.
- Add Sprite2D, richer containers, font/theme resources, and per-backend
  capability indicators only alongside runtime and renderer support.
- Implement scrollbar thumb dragging and keyboard accessibility for ScrollBox.
- Bring GX2 and RSX clipping, wrapping, and scroll behavior up to the SDL2 path.
- Finish the Engine-rendered viewport before treating the Project Editor as a
  complete NodeUI authoring tool.

## ECS architecture note

Godot's scene tree is an object-oriented `Node` hierarchy, not a conventional
entity-component-system. Proteus should keep its Godot-like scene tree and
signals as the authoring model. Data-oriented components can remain an internal
runtime implementation for selected systems such as physics and rendering;
they should not replace the user-facing Node hierarchy or force every Control
node into a generic ECS API.
