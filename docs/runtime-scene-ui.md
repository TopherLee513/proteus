# Runtime types, nodes, and UI

This is a Proteus-owned C++17 runtime API inspired by Godot's familiar names and
parent/child scene model. It does not import Godot source or claim Godot API,
scene-file, resource, or script compatibility. Godot-specific integration stays
behind the Runtime and Workbench alpha gates.

## Value and math types

`proteus/types.hpp` provides `Vector2`, `Vector2i`, `Vector3`, `Vector3i`,
`Vector4`, `Vector4i`, `Rect2`, `Rect2i`, `AABB`, `Plane`, `Quaternion`,
`Basis`, `Transform2D`, `Transform3D`, `Projection`, `Color`, `RID`, `Image`,
`Texture`, `Mesh`, `Material`, `ShaderSource`, `AudioStream`, `Light`,
`Camera`, `Environment`, `InputEvent`, `Animation`, `Skeleton`,
`CollisionShape`, `Font`, and packed array aliases. `Array`, insertion-ordered
string-key `Dictionary`, and the first `Variant` subset cover nil, booleans,
integer/float, string, vectors, arrays, and dictionaries. These are portable
Proteus types, not Godot's binary layouts or complete `Variant` semantics.

C++ has no callable `Vector2.new()` syntax because `new` is a language keyword.
Use aggregate values or the factories:

```cpp
proteus::NodeUI panel("Panel");
panel.size = proteus::make_vector2(640, 360);

proteus::Array values{1, "menu", proteus::Vector2{8, 12}};
proteus::Dictionary properties;
properties["title"] = "Main Menu";
properties["size"] = proteus::make_vector2(640, 360);
```

## Scene and UI nodes

`proteus/scene.hpp` adds `Node`, `Node2D`, `Node3D`, `NodeUI`, `Control`,
`Panel`, `HBoxContainer`, `VBoxContainer`, `TabContainer`, `ScrollBox`, `ItemList`, `TextureRect`, `Button`, `CheckBox`, `Label`, and `LineEdit`, with owned children, parent links, arbitrary
`Component` attachments, and pointer/touch hit dispatch through `SceneTree`.
`SceneTree::dispatch_input` also handles portable navigation and accept
actions, tracks an initially focused button, and activates it from keyboard or
mapped controller input. The SDL2 renderer highlights the focused button.
`ItemList` owns its row strings, enforces selection bounds, and emits
`item_selected(size_t)` when selection changes. Scene JSON stores newline-
delimited `items`, `selected`, and `row_height` strings. Pointer/touch selects a
visible row; after pointer focus, up/down keyboard and mapped controller input
changes the selection. Serialized scene connections invoke a bound no-argument
method; direct C++ signal listeners receive the selected index. SDL2, GX, GX2,
and RSX draw themed rows and clipped text when optional TTF support is linked.
The GX/GX2/RSX adapters currently reject viewports requiring more than 116
simultaneously visible rows; parent ScrollBox clipping lets larger lists scroll
through that window. This is a backend cache-key limit, not a data limit.
The Workbench Inspector edits the serialized rows, selected index, row height,
layout, and signal connection, and its preview displays the rows. The preview
is still an ImGui drawing path rather than a Proteus Engine viewport.
`NodeUI` exposes logical-pixel `position`, `size`, custom minimum size,
normalized left/top/right/bottom anchors, and pixel offsets. `CheckBox` extends
Button, toggles on pointer/controller activation, serializes its checked state,
and emits `toggled(bool)` only when the value changes. SDL2, GX2, and RSX
renderers draw its box and state mark; SDL2 labels require SDL2_ttf, and the
console adapters use their existing text path. `LineEdit` supports pointer focus, UTF-8 text entry, an optional
character limit, UTF-8 code-point caret movement, shift-selection, select-all,
Backspace/Delete, and submit/text-change callbacks through
`SceneTree`. `SceneTree::focus_next_text_control` cycles through enabled,
visible, editable LineEdit nodes in scene order and wraps in either direction.
`SceneTree::focus_next_control` extends navigation to a shared tree-order chain
of enabled Buttons and editable LineEdits. Initial focus, pointer-selected
Buttons, controller traversal, accept activation/submission, visibility and
disabled-parent filtering, and Wii U display scoping use the same SceneTree
state. The SDL2 UI renderer maps `Tab` and `Shift+Tab` to that mixed traversal,
routes SDL
text/editing events, and starts/stops SDL text input for mobile keyboards. Its SDL2 renderer draws
text and placeholders when SDL2_ttf is available. The SDL2 UI renderer resolves anchors against its parent control or
the viewport and applies the custom minimum size. This is a composition-ready scene tree, not a full archetype ECS or
the complete Godot node lifecycle.

`HBoxContainer` and `VBoxContainer` lay out visible direct `NodeUI` children
in scene order. `padding` and `separation` set pixel spacing; `cross_alignment`
defaults to `fill` and can also place children at the beginning, center, or end
of the cross axis. `main_alignment` controls spare main-axis space with
`begin`, `center`, `end`, or `space_between`. The legacy `fill_cross_axis` JSON
setting remains supported. Per-child `expand_horizontal` and `expand_vertical`
flags share available main-axis space equally when enabled. Nested boxes
contribute their content minimum size, including descendant minimums, padding,
and separation. Manual position and anchors are ignored while a child is
inside a box container, and layout does not rewrite those serialized
properties. The same `resolve_control_rect` result drives
SDL2/GX/GX2/RSX drawing and SceneTree pointer hit testing.

`Signal<...>` is a typed C++ signal primitive with multiple listeners,
connection IDs, explicit disconnect, and snapshot emission. `Button::pressed`,
`CheckBox::toggled`, `LineEdit::text_changed`, and `LineEdit::text_submitted` use it while retaining
direct lambda assignment for existing code. `Node::get_node` and
`SceneTree::get_node` resolve relative child paths, `.` and `..`, and absolute
paths rooted at the scene root. Scene JSON can store validated Button
`pressed`, CheckBox `pressed`/`toggled`, and LineEdit `text_changed`/`text_submitted` connections, with a
target NodePath and named method. C++ callers explicitly bind those methods on
a SceneTree and then call `connect_scene_signals`; missing paths, invalid
method names, and unsupported source/signal pairs fail setup. This is a
serialized C++ callback bridge, not a script-method registry. The Node Inspector
can author and inspect the supported connections, but it cannot register or
execute script methods.

`Theme` is a shared, backend-neutral style resource attached to any `NodeUI`.
Descendants inherit the nearest assigned theme. Its current palette covers
panel fill/border, normal/hover Button colors, text and focus colors, plus
border width and padding. The default palette is charcoal and graphite with
white text and a restrained dark-red focus accent. The native SDL2 renderer draws `Panel` backgrounds
and outlines and applies inherited palette colors to buttons, labels, and
LineEdit; when no
theme is attached, per-control Button/Panel colors remain in effect. Theme
serialization and typography/font resources are still pending. The Project Manager currently
uses the default palette. User-editable theme resources and a theme editor are
planned, not implemented.

`TabContainer` treats each direct child as a page. `current_tab` selects the
visible page, and `tab_bar_height` controls its header. Inactive pages are
excluded from processing, rendering, pointer hit testing, and keyboard focus.
Clicking a header segment switches pages and clears focus from controls that
became hidden. Scene JSON stores both properties and rejects a selected index
outside the child range. SDL2, GX2, and RSX draw the selected segment using the
accent color. After a header is clicked, left/right keyboard or mapped
controller navigation changes the selected page, wraps at either end, and
emits `tab_changed`. Page names render as header labels when the renderer has
an opened font. A focused header has a visible outline in SDL2 and a brighter
selected accent in GX/GX2/RSX. Console text output still depends on the
platform's SDL2_ttf availability; no console pixels have been validated.

### UI interaction and project file dialogs (planned)

Signals and NodePath lookup are available to C++ and serialized scene JSON.
Signal callbacks still require explicit C++ method binding at runtime; script
registration and GDScript remain later work behind the Runtime and Workbench
alpha gates.

`FileDialog` is also pending. It should be a `Control` with Open File, Open
Folder, and Save File modes, a current-directory view, hidden-file policy,
filters, and explicit `file_selected` / `dir_selected` callbacks. The default
backend must browse the project's virtual filesystem and respect platform
mounts; it cannot assume a desktop-native picker exists on consoles. A host
native picker can be an optional Workbench service, not a target runtime
dependency.

The Proteus Editor currently draws a host-side 640×360 scene preview for
Control, Panel, Button, CheckBox, Label, TextureRect, and Sprite2D nodes. Its
CheckBox preview draws an outlined box, checked mark, and label from the saved
scene properties. Clicking a
visible node selects it in the existing Inspector; dragging a selected control
updates its serialized position. This is an authoring
preview only: TextureRect/Sprite2D show resource placeholders, and 3D
MeshInstance3D/Camera3D/DirectionalLight3D are not visualized yet. The desktop
preview is not yet routed through `Sdl2UiRenderer`; matching appearance between
the Editor and target runtime remains an explicit task.

Components are owned by their node. `Node::add_component<T>(...)` constructs a
component and returns a reference; `get_component<T>()` returns the first
compatible attachment. Enabled components process before visible children.
Components or child nodes appended from a process callback begin on the next
update. `remove_child` returns an empty pointer when called on a node currently
processing.

`Proteus::proteus-ui-sdl2` provides a renderer for `TextureRect`, `Button`, and
`Label`.
It loads image resources through SDL2_image when available, or through the
Proteus libpng fallback on SDKs that provide libpng but not SDL2_image. The
fallback is PNG-only. It draws button backgrounds and borders through SDL_Renderer, and draws labels through
SDL2_ttf when present. `SceneTree::pointer_down` accepts logical coordinates
from SDL mouse or touch events. Controller selection uses semantic directional
actions rather than a simulated pointer. The sample menu in
`templates/proteus-game-testbed` adapts SDL keyboard, GameController, raw
joystick, mouse, and touch events to the same SceneTree dispatch path.

```cpp
auto root = std::make_unique<proteus::Control>("MainMenu");
auto logo = std::make_unique<proteus::TextureRect>("Logo");
logo->texture_path = "assets/images/mascot.png";
logo->position = proteus::make_vector2(320, 32);
logo->size = proteus::make_vector2(160, 160);
logo->anchors = {0.5f, 0, 0.5f, 0}; // centered horizontally
logo->offsets = {-80, 32, 80, 192};
root->add_child(std::move(logo));
```

The `Proteus::proteus-scene-json` package target is enabled by default and
loads schema-v1 `.scene.json` documents. It prefers an SDK JsonCpp package;
otherwise CMake fetches pinned JsonCpp 1.9.6 into the Engine build's `_deps`
directory. Offline builds can set `PROTEUS_JSONCPP_SOURCE_DIR` to an existing
1.9.6 checkout. Its version is checked and its license is installed with the
Engine. It currently instantiates
`Node`, `Node2D`, `Node3D`, `Control`, `Panel`, `WiiUGamePadViewport`, `TextureRect`,
`Button`, `Label`, `AudioStreamPlayer`, and `VideoStreamPlayer`; preserves unconsumed string
properties; rejects unknown runtime node types; and limits documents to 16 MiB,
128 nested levels, and 10,000 nodes. Resource paths must be relative and cannot
traverse above the supplied resource root. This is a bounded runtime loader,
not full Editor-to-game export. The GamePad viewport is represented in the
runtime tree, and the SDL UI renderer and SceneTree can select its subtree for
secondary-display preview and input routing. `WiiUSceneInputRouter` translates
VPAD button/touch samples into display-selected SceneTree events. Wii U GX2
display passes are connected to the optional native `Proteus::proteus-ui-gx2`
renderer. It traverses the selected TV or GamePad scene subtree and draws
Button backgrounds, TextureRect images with the four aspect modes, and Button
captions/Labels when the SDK SDL2_ttf port is available. It requires prepared
GX2 color/textured shader groups, an active WHBGfx display pass, and target
image/font ports. The renderer source and link probe cross-compile; Wii U
pixels, font appearance, and hardware display behavior have not been tested.

`load_scene_json_file` uses the scene file's parent directory as the default
resource root. Pass the project root explicitly when scene files live in a
subdirectory but assets are resolved from the project root. The JSON-string
loader continues to use only the caller-supplied resource root.

`Node3D`, `MeshInstance3D`, `Camera3D`, and `DirectionalLight3D` instantiate as
typed runtime nodes. `Node3D` scene properties `position` and `scale` are
serialized as finite comma-separated triples, and `rotation_quaternion` as a
finite `(x,y,z,w)` quadruple. The runtime instantiates these values into its
`Transform3D` basis and origin. The Editor Inspector exposes the same fields
for `Node3D`, `MeshInstance3D`, `Camera3D`, and `DirectionalLight3D`. A mesh
path is resolved and retained on `MeshInstance3D`; the optional renderer below
loads and draws it. `Node3D::global_transform()` composes local TRS with all
`Node3D` ancestors, including across generic `Node` parents; detached nodes
return their local transform. The current renderer consumes that composed
transform. Euler editing, full node-owned resource lifetime, and 3D rendering
on the native console backends remain pending.

## Optional 2D physics

With `PROTEUS_ENGINE_ENABLE_BOX2D=ON`, `Proteus::proteus-physics2d-scene`
connects enabled `PhysicsBody2DComponent`s to `Node2D` boxes. Scene JSON uses
`physics2d_shape=box`, `physics2d_dimensions` (half extents),
`physics2d_dynamic`, `physics2d_density`, and `physics2d_enabled`. The Inspector
authors these fields, and generated SDL2 projects step this world when the
optional target is installed. The bridge composes parent translation and
rotation, and accepts positive non-uniform scale while the resulting axes stay
orthogonal. Degenerate, mirrored, or sheared transforms are rejected. Direct
consumers own the step schedule. Runtime box resizing preserves the body and
its velocity; the scene driver detects Node2D scale changes and replaces the
fixture on the next physics step. Linux tests cover refreshed contact bounds.
Android arm64, GameCube, Wii, Wii U, and PS3 C consumers link, and scene
adapters compile; target behavior on consoles remains unverified.

`Node3D` and `MeshInstance3D` Inspector properties also support an optional
Bullet collider: `physics_shape` (`box`, `sphere`, or `capsule`),
`physics_dimensions` (three comma-separated values), `physics_mass` (zero for
static), and `physics_enabled`. With `PROTEUS_ENGINE_ENABLE_BULLET=ON`, the
runtime JSON loader creates a `PhysicsBody3DComponent` from these properties;
without Bullet it preserves them as ordinary strings and does not create a
body. The generated SDL2 project template creates and steps `PhysicsScene3D`
each frame when that optional target is installed. Applications using the
runtime APIs directly remain responsible for stepping it. Bodies can be nested
under translated and rotated ancestors with positive orthogonal scale, including
non-uniform scale when the composed body basis stays orthogonal. A rotated child
that produces shear under a non-uniform parent is rejected. Box colliders accept
positive non-uniform local scale; Y-axis capsules accept distinct vertical and
equal radial scale; spheres require uniform scale. Mirrored, degenerate, and
sheared bases are rejected. Local scale is preserved during pose synchronization,
and Node3D scale edits resize the registered Bullet collider on the next physics
step. Friction, restitution, and 16-bit collision layer/mask values
are authored in the Inspector and stored as `physics_friction`,
`physics_restitution`, `physics_collision_layer`, and
`physics_collision_mask` scene properties. Bullet uses its reciprocal group
and mask filter: both bodies must permit the other's layer for contact.

The Inspector can add a 3D Hinge joint to a body and select a second physics
body by its scene UUID. Scene properties store `physics_joint_type=hinge`,
`physics_joint_body` (the target body's UUID), local `physics_joint_pivot_a`/
`physics_joint_pivot_b`, and local `physics_joint_axis_a`/`physics_joint_axis_b`.
`physics_joint_enabled` controls the component. JSON loading requires both
nodes to have IDs and physics bodies; missing, self, or non-body targets are
reported as errors. `PhysicsScene3D` resolves UUIDs at step time, creates the
hinge after its bodies, and removes the constraint when disabled or removed.
Console compile/link evidence exists; runtime joint behavior on target remains
unverified.

When the optional `Proteus::proteus-scene-gltf` target is built, its
`SceneGltfRenderer` loads and caches a `MeshInstance3D`'s static glTF scene,
resolves external base-color images through the selected image decoder,
composes glTF node and
Proteus scene transforms, and submits indexed triangles through `Proteus::gfx`.
The caller supplies a column-major view-projection matrix, or the first visible
`Camera3D` derives one from its global transform, FOV, clipping planes, and the
graphics-device output dimensions. `projection`, `field_of_view_degrees`,
`orthographic_size`, `near_plane`, and `far_plane` are editable scene properties
with runtime validation. The caller
owns clear and present. The renderer reports missing image support and backend failures
instead of dropping referenced images silently. External base-color files,
`data:` URIs, and buffer-view images are accepted; embedded images are capped
at 32 MiB and decoded through SDL2_image or the PNG-only fallback;
formats unavailable in the selected decoder return an error. `Camera3D` also supports
`projection: "orthographic"` with a positive `orthographic_size` (the vertical
world-space extent); perspective remains the default. The Inspector exposes the
projection selector and appropriate size field. Depth buffering on SDL's
geometry path, metallic-roughness PBR, animation, skinning, morph
targets, and separate imported-mesh selection are not
implemented. Linux software-renderer tests cover textured output and both
camera projections, and an OpenGL test covers depth occlusion; Wii, Wii U, and PS3 have
compile-only evidence for this module.

Visible `DirectionalLight3D` nodes participate in static glTF rendering. The
renderer uses the world-space direction opposite the light's local -Z ray
direction and applies Lambert diffuse lighting to vertex colors with a fixed
0.12 ambient floor. It
uses imported normals or generates shared vertex normals from triangles when
the glTF mesh has no `NORMAL` attribute. Light `color` and non-negative `energy`
are scene properties editable in the Inspector. This is a compatibility
baseline, not glTF metallic-roughness/PBR shading; the current implementation
updates CPU mesh colors before each lit draw and does not add GPU shader stages.

The project initializer writes a runtime-loadable UI scene using `Control`,
`TextureRect`, `AudioStreamPlayer`, `Label`, and `Button`, with `texture` and
`stream` resource fields matching the runtime parser. When scene JSON, SDL UI,
image, and font targets are installed, generated CMake apps load the project's
main scene through SDL_RWops, render it, and start its first autoplay audio
node. Without those optional targets, CMake selects the SDL asset fallback.
This startup path has passed a Linux dummy-driver smoke run; Android APK assets
and console execution remain unverified.

The testbed's `--menu` loads `scenes/main.scene.json` through the installed
Engine package when that target is present. `--scene` selects another document
and `--resource-root` overrides its resource base. Otherwise, the testbed uses
its C++ menu fallback. Scene documents are read with SDL_RWops, allowing SDL's
Android asset provider to supply packaged scenes. The current Android target
build links `libmain.so`; APK packaging and device execution remain open.

For an offline build, point the Engine at a reviewed JsonCpp 1.9.6 checkout
with `-DPROTEUS_JSONCPP_SOURCE_DIR=/path/to/jsoncpp-1.9.6`. CMake compiles the
reader, value, and writer sources into the Engine archive and installs the
JsonCpp license. Fetching happens during Engine configuration, never during
toolchain evaluation, and no vendor SDK files are modified.

## Audio and video streams

`AudioStream` stores PCM metadata/data and an optional file path;
`AudioStreamPlayer::play()` supports WAV through SDL queued audio on SDL2
targets, and MP3 through SDL2_mixer only when the target ships its MP3 decoder.
Looping requires SDL2_mixer. The current SDL2 queued-audio path is one-shot.
WAV output has compile evidence in the existing cross-platform sample, but
device playback still needs per-console runtime checks. `AudioStreamPlayer`
also stores an explicit output route (`Main`, generic controller speaker, Wii
Remote speaker, or Wii U GamePad). The Inspector can author that route and an
optional controller device ID, but the SDL backend returns an unsupported
error for non-main routes; this prevents an authored controller sound from
silently playing through the TV/main output. Lua bindings and platform speaker
backends do not exist yet.

`VideoStream` stores a media path. `VideoStreamPlayer::play_to_completion()`
uses the existing optional FFmpeg decoder and is synchronous and silent; it is
not a real-time stream node or audio/video synchronizer. PS3, Wii, and Wii U
profiles currently do not have a verified Proteus FFmpeg package, so video is
reported unavailable there. Wii U has a community FFmpeg-wiiu port and an
experimental player using it; it still needs a recipe, a linked Proteus sample,
and hardware validation. No fake player fallback is provided.

`TextureRect` supports project-relative image selection in the Editor and four
stretch modes: ignore aspect, keep aspect, keep aspect centered, and keep aspect
covered (the last mode clips to the control bounds). SDL2, Wii U GX2, and PS3
RSX UI adapters draw textured controls. GX2 supports selecting the primary or
Wii U GamePad scene subtree; RSX draws the primary tree. Image pixels use
`PackedByteArray` storage in the portable image type, while scene files store a
resource path rather than embedding image bytes.

## Platform boundary

The node model compiles independently of graphics and media. SDL2 UI uses the
target SDL2 renderer; GX2 and RSX adapters submit native backend geometry.
Text requires SDL2_ttf. The standard PS3 workspace does not contain it, but
the existing Proteus-owned PS3 TTF overlay does. Reconfiguring the Engine with
that overlay builds the TTF adapter and RSX UI; the linked sample ELF contains
SDL_ttf and FreeType symbols. This proves a font-capable link, not glyph output
on a PS3. Textured controls require a target image decoder;
PS3 now uses SDL2_image 2.8.4's stb PNG/JPEG backend, with decode/display still
unverified and WebP unavailable.
Audio/video methods also report a specific unavailable reason when their target
module is absent. These adapters are compile/link verified only; console
framebuffer output and accelerated SDL2 renderer support remain unverified.

Next: validate the linked menu sample and live controller input on Linux, Wii,
Wii U, and PS3; add pixel-level tests for native GX2/RSX draws; implement
event-driven scene processing; and evaluate per-target video codecs.
