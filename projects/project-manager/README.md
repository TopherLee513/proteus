# Proteus Project Manager prototype

This is an Engine-backed host application built as a Proteus Project. It loads
`scenes/project-manager.scene.json` through the runtime scene JSON loader, then
populates the NodeUI library, project details, target selection, and build
status areas. It uses the host `Proteus::project-library` and Workbench build
services for current project discovery and build requests.

Configure and build with the root preset after building/installing a compatible
Proteus Engine package:

```sh
cmake --preset host-project-manager
cmake --build --preset host-project-manager
ctest --test-dir build/proteus-project-manager -R project_manager_ui_smoke --output-on-failure
```

The finite `--frames COUNT` mode is intended for smoke tests. The GUI runs the
same renderer and scene setup with SDL's dummy video/audio drivers in CTest.
The 2D viewport loads the project's serialized scene and resolves resources
from that project root, so TextureRect nodes display the same project images
used by the built application. Select a node in the Scene Tree or click it in
the viewport; drag to move it and use its lower-right handle to resize it.
Changes save back to the declared main scene and participate in Undo/Redo.
The project file browser lists project-root folders and files and supports
name filtering. The Scene Tree can add Label, Button, TextureRect, Panel,
CheckBox, LineEdit, and ColorRect nodes and remove a selected child. Inspector
field definitions live in Editor-owned component controllers; runtime nodes
hold their scene data and do not contain Inspector presentation state. The
Inspector edits supported component properties, including vector geometry and
ColorRect RGBA color. Resource fields open a project-root picker for supported
texture, audio, and video resources. TextureRect also has Quick Select, which
lists only image files from the project. A 3D model picker remains unavailable
until the Editor has a 3D scene graph and renderer-backed viewport.
`PROTEUS_PROJECT_MANAGER_DATA` can point to an alternate resource directory;
installed builds otherwise resolve `share/proteus/project-manager` relative to
the executable. The host project-library root defaults to
`~/dev/ProteusProjects` and can be changed through workspace settings.

Project rows show a default Proteus icon. If a project contains `icon.png` at
its root or `assets/icon.png`, that icon is used in the list and selected
project header. The feature table derives **Required** from node types in the
main scene, **Linked** from explicit Engine module targets in the project's
root `CMakeLists.txt`, and **Verified** only from a project-specific
`.proteus/verification/<platform>.json` record containing
`"runtime_verified": true`. Red means the corresponding check is false or no
evidence exists; it does not mean the SDK itself is broken. Compile/link
availability stays distinct from runtime verification.

This prototype is not Android-ready: it still links POSIX Workbench and
host-build services. Android Project Manager and Editor targets should reuse
portable project/scene/UI libraries, and must exclude SDK Manager and host
process services. See [the Android and install layout plan](../../docs/architecture/install-layout.md).
