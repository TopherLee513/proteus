# NodeUI Inspector coverage

The current Workbench Inspector edits the same string properties stored in
`*.scene.json`; saving the scene therefore preserves the values used by the
runtime loader. Controls are grouped by node type rather than exposing
arbitrary backend internals. This is useful authoring coverage, but it is not
yet the complete professionally editable NodeUI system requested for the
Engine-backed Editor.

## Current authoring surface

The Engine-rendered Project Editor currently exposes an explicit initial
subset: NodeUI position/size, normalized anchors, pixel offsets, custom minimum
size, enabled/visibility and expansion state; Button/Label text; CheckBox
caption/state; Label wrapping; LineEdit text, placeholder, maximum length, and
editable state; and project-relative TextureRect, MeshInstance3D,
AudioStreamPlayer, and VideoStreamPlayer resource paths. Values save to the
scene document and participate in bounded undo/redo. Per-node Theme overrides
expose six RGBA tokens and border/padding values using the existing scene JSON
schema. Generated fields use the Engine `ScrollBox`; invalid values show a
field-level error and move into view.
Rows reflow at shorter window heights; lower-priority help text is hidden if
space is tight. Scrollbar interaction and error presentation still need visual
review. The resource fields author paths only; they do not assert that each
media format or renderer is available on every target. Per-node defaults,
reset controls, typed property metadata, file-browser integration, and the
remaining properties in the table remain open work.

| Node | Inspector properties | Runtime status |
| --- | --- | --- |
| Node | Name, visibility | Scene hierarchy and visibility traversal |
| Node2D | Position, scale, rotation, visibility, optional 2D box physics | Transform and optional Box2D path |
| Node3D | Position, scale, quaternion rotation, visibility, optional collider/joint | Transform and optional Bullet path |
| Control / Panel | Position, size, anchors, offsets, minimum size, visibility, enabled; Panel background, border, and border width | SDL2, GX2, and RSX Panel rendering; GX Panel rendering added |
| HBoxContainer / VBoxContainer | Control layout, child spacing and padding, main/cross alignment; child main-axis expansion | Shared scene-order layout with nested minimum propagation, equal expansion shares, and begin/center/end/space-between alignment |
| TabContainer | Control layout, current page, tab height, `tab_changed` | SDL2/GX/GX2/RSX selected tabs; page-name labels when fonts are available; shared pointer, keyboard, and controller routing |
| ScrollBox | Control layout, horizontal/vertical scrolling, scrollbar visibility, wheel step, `scrolled` | SDL2/GX2/RSX child clipping, scroll offsets, and automatic scrollbar drawing; input/drag dispatch is shared in the scene tree |
| ItemList | Newline-delimited items, selected row, row height, Control layout/anchors, enabled state, theme, and `item_selected` signal | Shared selection model and input; themed row/text drawing in SDL2, GX, GX2, and RSX; maximum 116 simultaneously visible rows on GX/GX2/RSX |
| TextureRect | Control layout, project-relative image, aspect mode, texture filter | SDL2 image texture path |
| MeshInstance3D | 3D transform, project-relative glTF/GLB mesh, optional physics | Static glTF/GLB scene rendering |
| Camera3D | 3D transform, projection, FOV/orthographic size, near/far planes | SDL 3D camera path |
| DirectionalLight3D | 3D transform, color, energy | Basic static mesh lighting |
| Label | Control layout, text, wrapping | SDL2_ttf when available; GX2/RSX wrapping is not complete |
| Button | Control layout, text, `pressed` | SDL2 click, keyboard, and controller activation |
| CheckBox | Control layout, text, checked, `pressed`/`toggled` | SDL2 interaction |
| LineEdit | Control layout, initial text, placeholder, maximum characters, editable, text signals | SDL2 text input and UTF-8 cursor editing |
| AudioStreamPlayer | Stream path and project file picker, autoplay, looping, output route | Main SDL audio route only; controller speaker routes are metadata |
| VideoStreamPlayer | Stream path and project file picker, autoplay | Optional host FFmpeg path; console video is unsupported |
| WiiUGamePadViewport | Control layout, visibility, enabled | Scene routing exists; native DRC output is not implemented |

The current ImGui Workbench file picker uses a reusable project resource
browser for image, model, audio, and video fields. Project resource browsing
stays under the project root, skips hidden entries and symlinks, sorts folders
before files, and filters files by extension. This supports Editor resource
selection; it is not yet a portable runtime `FileDialog` Node.

`Sprite2D` is deliberately not offered in the node picker: it has no runtime
class or renderer yet. `TextureRect` is the supported image node. A node type
should appear in the picker only after its serialized properties load and it
has an explicit backend status.

New child nodes now receive type-specific starting dimensions, layout fields,
and identity transforms where applicable. Changing a node type resets its
properties to that type's defaults; **Reset Properties** restores those same
defaults while preserving the node's identity, name, and children. Scene-root
Control nodes keep fill-parent anchors. These defaults are an editing baseline,
not a layout container: users still position or anchor each child explicitly.

## Theme status

The Engine has a customizable C++ `Theme` attached to a `NodeUI`. Descendants
inherit the nearest assigned theme. Scene JSON now stores per-node Theme
overrides, and the Inspector can edit them. Its current tokens cover panel
background and border, button normal and hover colors, text, focus, border
width, general padding, and button padding. SDL2 consumes these tokens; GX2 and
RSX apply colors and border width, and their button labels now fit and clip
inside the configured button padding. The GX Panel adapter applies inherited
background, border, and border width. General Panel content padding is not
applied consistently yet. A default charcoal, gray, ivory, and dark-red palette
exists in code.

This is an initial style resource, not a finished theme system. Scene JSON does
not yet reference reusable external theme assets, and there is no dedicated
Theme Editor. GX2 and RSX still use fixed widget geometry and spacing; only
button label padding is applied there, while the general padding token is not.
The current Workbench's ImGui theme is
separate from the Engine theme. A polished shared
design system still needs component states, typography and spacing scales,
icons, accessibility/focus contrast checks, serialized theme assets, and
visual testing at several resolutions.

## Console status

“Built and linked” below means compile/link evidence from the recorded local
SDK profile. It does not prove the interface runs correctly on hardware.

| Platform | NodeUI evidence | Runtime/visual evidence | Remaining platform work |
| --- | --- | --- | --- |
| Linux | SDL2 UI library and sample menu build/link. | Dummy-driver sample creates and renders UI; no complete visual review. | Layout/interaction polish, screenshot-based regression coverage, and live Editor preview. |
| GameCube | `proteus-ui-gx` compiles/links over GX and draws Panel backgrounds/borders; scene and SDL2 UI libraries also compile/link. | No console/emulator UI run or GX NodeUI pixels. | Expand beyond Panel, input/focus, clipping, text and image widgets; validate on hardware. |
| Wii | `proteus-ui-gx` compiles/links over GX and draws Panel backgrounds/borders; scene and SDL2 UI libraries also compile/link. | No console/emulator UI run or GX NodeUI pixels. | Expand beyond Panel, input/focus, clipping, text and image widgets; validate on hardware. |
| Wii U | GX2 UI target and independent consumer compile/link through a fresh installed Engine package. It draws Panel, Button, TextureRect, Label subsets; ScrollBox offsets and clips children and draws scrollbars. | No TV/GamePad UI rendering or input run on hardware. | Text wrapping, remaining widgets, general spacing, and TV/DRC visual validation. |
| PS3 | RSX UI target and independent consumer compile/link through a fresh installed Engine package. It draws Panel, Button, TextureRect, Label subsets; ScrollBox offsets and clips children and draws scrollbars. | No RSX UI pixels or hardware run. | Text wrapping, remaining widgets, general spacing, and hardware validation. |
| Xbox (nxdk) | `proteus-ui-sdl2` compiles as an NXDK static library in the recorded build. | No Xbox UI runtime or framebuffer test. | Validate the SDL renderer against NXDK display behavior, then test UI and input on hardware/emulator. |
| Xbox 360 | No Proteus SDL2/UI build is established for LibXenon or XSDK. | No UI runtime evidence. | Resolve a supported Xbox 360 SDK/SDL renderer first, then implement and verify its NodeUI path. |

The host SDL2 adapter and Wii U/PS3 native adapters are distinct renderers;
having the same scene nodes compile does not yet guarantee identical visual or
interaction behavior across them.

## Layout and workflow direction

The Build Settings window now has a Project Feature Status table for NodeUI,
controller/UI input, image, font, audio, video, glTF, and 2D/3D physics. Required state is inferred
from the active scene; Linked checks for the platform-specific Engine target
inside a root `target_link_libraries(...)` command; Verified is set only after a successful
current-profile project build with the saved scene. This is compile/link
evidence, not runtime validation. Subdirectory link declarations and external
source edits are not tracked yet, and persistent build receipts are still
needed.

The table reports Wii U GamePad output separately. A scene with
`WiiUGamePadViewport` requires it only for Wii U builds, where it is currently
unlinked because native DRC output is not implemented. Other platform exports
ignore this Wii U-only requirement.
Interactive controls identify the platform input target (`proteus-input-pad`,
`proteus-input-wpad`, `proteus-input-wiiu`, `proteus-input-ps3`, or
`proteus-sdl2` for the listed SDL profiles). Xbox 360 currently has no mapped
input adapter. This target mapping reflects library availability only; controller
behavior still needs platform-specific runtime validation.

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
- ScrollBox now captures mouse/touch drags on its scrollbar thumb and maps
  keyboard directional actions to its enabled scroll axes after wheel or thumb
  interaction. The shared scene input path is tested on Linux; renderer and
  hardware behavior still need platform-specific verification.
- Add GX2/RSX ScrollBox clipping, child offsets, and scrollbars (compile/link
  verified for Wii U and PS3). Text wrapping, runtime pixel parity, and hardware
  behavior remain open.
- Apply shared Theme tokens consistently in GX/GX2/RSX, and save/load reusable project theme resources.
- Finish a cross-platform style guide and verify contrast, scaling, keyboard and
  controller focus, and widget states with screenshots and target captures.
- Finish the Engine-rendered viewport before treating the Project Editor as a
  complete NodeUI authoring tool.

## ECS architecture note

Godot's scene tree is an object-oriented `Node` hierarchy, not a conventional
entity-component-system. Proteus should keep its Godot-like scene tree and
signals as the authoring model. Data-oriented components can remain an internal
runtime implementation for selected systems such as physics and rendering;
they should not replace the user-facing Node hierarchy or force every Control
node into a generic ECS API.
