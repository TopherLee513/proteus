# ProteusSDK Editor and component roadmap

## Project Manager as the first Engine-built frontend

The Project Manager is the first standalone Proteus Project intended to use
Proteus Engine and NodeUI. Its initial vertical slice lists projects, shows
project metadata, selects a build target, and submits a build request to the
existing host Workbench services. Opening a project transitions in the same
window to a first Engine-rendered NodeUI Project Editor. That screen loads the
project's main `.scene.json` document, draws its supported 2D UI nodes through
`Sdl2UiRenderer`, and routes scene button and line-edit signals to visible
status text. The project file panel reads the selected root directory through
the shared resource listing service. A hierarchical Scene Tree selects loaded
runtime nodes, and the Inspector edits NodeUI position/size, common text and
Boolean properties, and selected image/model/audio/video resource paths.
Changes save to the scene and use bounded undo/redo. This is an early editor
shell: the file panel is not expandable, the Inspector schema is incomplete,
the build action is Linux-only, and the current 2D renderer does not preview 3D
meshes. The Manager still uses host-only project/build APIs; it is not yet an
Android application.
The host SDK Manager remains a separate Workbench tool and is intentionally
excluded from any future Android Project Manager or Editor build.

Implementation order:

1. Finish and test the native Engine-backed Project Manager against installed,
   relocatable Engine and Manager packages.
2. Extract portable project metadata, scene document, selection, and UI model
   code from POSIX filesystem/process services. Keep Git, SDK discovery,
   package installation, and target build execution in host-only adapters.
3. Split reusable frontend libraries from each application shell so the
   Project Manager, SDK Manager, and Editor share project browsing, scene tree,
   inspector, dialogs, theme, and build-status components without linking the
   Workbench GUI or SDK Manager into runtime applications.
4. Add an Android application shell using the Android NDK and Engine Android
   profile. Provide project browsing/import through Android's document APIs;
   omit SDK Manager operations. The first Android milestone is UI and scene
   editing with local project data, followed by preview workflows. Building
   console targets stays on a supported host until a separate remote-build
   design is implemented.
5. Build the Proteus Editor on the same portable UI/project libraries and
   Engine renderer, then add 2D and 3D authoring iteratively.

### Current handoff contract

- `proteus-project-manager` opens a project in place after validating its
  `proteus.project` and loading the metadata-selected main scene. `--open
  <directory>` exercises the Manager-to-Editor transition; `--editor
  <directory>` enters the Editor screen directly.
- The Engine Editor uses the Project Manager's SDL window and Engine UI renderer.
  It renders supported 2D NodeUI scene content and reports renderer failures to
  the process exit status. Four-frame SDL dummy-driver tests cover both the
  Manager and the transition path.
- The Scene Tree selects runtime nodes. The Inspector edits NodeUI
  position/size, anchors, offsets, custom minimum size, enabled and expansion
  state, inherited visibility, text and Boolean control properties, LineEdit
  maximum length, and project-relative resource paths for TextureRect,
  MeshInstance3D, AudioStreamPlayer, and VideoStreamPlayer. Changes save
  through the host scene document model, preserve signal connections and
  unrelated properties, and participate in bounded save-backed undo/redo.
  Inspector properties now live in an Engine `ScrollBox`; validation errors
  appear beside the failing field and are cleared as values are corrected.
  NodeUI theme overrides can be enabled and edited through the existing
  serialized color and spacing tokens. Remaining node fields, typed Inspector
  metadata, color picker/theme asset editing, visual validation of scrolling
  and theme pixels, resource browser integration, expanded file navigation, 3D
  mesh preview, and target selection remain future work.
- The current Inspector edits the serialized fields listed in
  [NodeUI Inspector coverage](ui-node-inspector.md), but property metadata,
  validation/reset controls, and undoable property editing are still needed
  before calling every node professionally editable.
- SDK Manager remains a host Workbench screen. A reusable Engine-backed SDK
  status/manager surface, separate from project editing and omitted on Android,
  remains future work.

Android UI status must distinguish source/configure, compile/link, APK package,
emulator, and physical-device evidence. A native Android Engine library alone
does not count as a shipped Project Manager or Editor APK.

This roadmap tracks the early ProteusSDK Editor shell and the product layers it
connects. `feature/editor-screen` implemented project metadata/bootstrap and
the initial Editor UI. `feature/editor-workspace-ux` makes the Project Editor
the primary workspace and adds the dockable layout, curated target picker,
separate manager screens, and project build actions. This
preview does not waive the
Runtime or Workbench alpha gates, establish scene-rendering support, or begin
Godot integration.

The UI uses Godot Editor as a workflow reference. Licensing and reuse boundaries
are documented in [Godot licensing and design boundaries](godot-licensing.md).

## Product responsibilities

| Component | Editor responsibility | Current state |
| --- | --- | --- |
| Proteus Engine | Runtime libraries, C ABI, SDL2 services, scene/resource loading, rendering backends | `proteus --init` generates a windowed SDL2 starter. The Engine loads and instantiates bounded `.scene.json` documents, including 2D UI and static glTF meshes. The Engine-backed Project Editor now loads the saved scene into a live 2D NodeUI viewport. The ImGui frontend still draws its own simplified scene preview; Engine-renderer parity and decoded texture display remain open. |
| Proteus Toolchain | Select compiler/SDK, isolate target dependencies, configure target build and packaging profile | Existing CMake dispatcher supports Linux, Wii, Wii U, and PS3 evidence. The Editor selects a Workbench SDK profile but does not yet persist project export profiles. |
| Proteus Manager | Shared manifest, project, SDK, portlib, process, build, and artifact services for CLI and GUI | `proteus --init` copies sample assets and emits a CMake SDL2-window project; manifest load/save/validation and `engine-project-build` are implemented. Discovery/browser, structured project JSON output, and transactional source portlib builds remain open. |
| Portlibs Manager | Resolve target SDK packages and Proteus-managed recipes | SDK-native roots and inventory exist. Generic recipe planning/build/install is incomplete; the Editor links to existing inventory/catalog operations without claiming recipe builds. |
| ProteusSDK Editor | Project setup, file/tree panels, scene editing, inspectors, viewport, build/output flow | The Engine-rendered 2D NodeUI viewport, runtime-node selection, saved position/size editing, and geometry undo/redo run in the Project Manager shell. Per-type Inspector coverage and authoring tools remain open. |

## E1.5 — Dockable Editor workspace (implemented; manual interaction check open)

- Make the project Editor a workspace separate from SDK Manager.
- Enable Dear ImGui docking using a pinned upstream docking tag; users can move,
  resize, dock, and tab the Project Files, Scene Tree, Viewport, Node Inspector, and
  Output windows.
- Close Output to reclaim its dock area for the Viewport and restore it from
  **Window → Output**. Persist layout in the Proteus workspace, not the project.
- Add Project and Build Settings windows and retain SDK Manager as a separate
  screen under Managers.
- Restrict the Editor target picker to Linux, Wii, Wii U, and PS3, which have
  recorded compile/link probe evidence. SDK discovery alone does not add a
  target to this short list.
- Put SDK Manager and Portlibs on separate tabs in the secondary manager screen.
- Add Project → Export Project with separate launcher/homebrew and installable
  package flows. Current adapters produce Wii DOL folders, Wii U HBL/WUHB
  outputs, and PS3 SELF/PKG artifacts; WAD and WUP adapters remain open work.
- Show **Build Engine** only while the selected target lacks the installed
  Engine package; keep Build Engine, Build Project, and Build Engine + Project
  in the Project menu.
- Acceptance: GUI compiles against the pinned docking dependency, settings
  dialogs open independently, and the layout persists after restart. Interactive
  docking and resize behavior still needs a manual GUI check. Recipe-driven
  portlib builds remain blocked on the Manager's staged build service.

## Delivery milestones

### E0 — Project identity and bootstrap (current)

- Maintain schema version 1 in `schemas/proteus.project.schema.json`.
- Keep title, description, semantic version, author, SPDX license expression,
  project type, Engine identity/version, language, entry point, main scene,
  asset roots, and build-system identity portable.
- Keep SDK paths, compiler paths, credentials, generated build directories,
  and window layout out of the shared manifest.
- `proteus --init` only creates files in an empty current directory. It emits a
  CMake C++ starter, a `Proteus::proteus-engine` link, an empty scene document,
  and an `assets/` directory.
- Validate required fields and reject absolute or parent-traversal paths.
- Acceptance: manifest tests pass; initialized project loads again; generated
  CMake target configures, builds, and installs through shared services.

### E1 — Editor entry screen (current)

- On a directory without `proteus.project`, show project data entry first.
- On a valid manifest, load the Editor screen; show malformed manifests with
  diagnostics and an explicit repair action.
- Provide project file list, metadata inspector, initial scene-tree scaffold,
  SDK/compiler status, build controls, and process output.
- Keep the viewport visibly unavailable until it can show a live Engine preview;
  do not present a fake running preview. Runtime scene loading already exists.
- Acceptance: compile the GUI, then exercise create/open/save/reload and repair
  flows interactively on Linux.

### E2 — Project discovery and reliable builds

- Add bounded project-root discovery and a browser for valid/invalid projects.
- Persist target profiles in an ignored local file; keep machine SDK paths out
  of `proteus.project`.
- Use the same Manager services from CLI and GUI for configure/build/test/install
  and artifacts. Show exact commands, cancellation, exit status, and logs.
- Acceptance: standalone external CMake project remains buildable without
  Engine; initialized Proteus project builds independently for Linux, then Wii U
  and PS3 where SDK/dependency availability permits.

### E3 — Scene document and builder (Proteus native; Engine runtime follows alpha)

- The host scene document model uses schema version 1 and supports the root
  choices `Node`, `Node2D`, `Node3D`, and `Control`. The Editor can create/save
  scenes, add child nodes, rename/change node types, reorder/reparent, undo/redo,
  and reopen the tree. UUID IDs are added to older scene files during load and
  persisted on save. Dirty scene snapshots are stored atomically under the
  Workbench state directory and offered for restore or discard when reopening
  the project; interactive crash/reopen validation remains open.
- This provides the initial project authoring flow. Runtime nodes preserve the
  editor UUID but the Editor does not instantiate them or show an in-engine
  preview. Scene schema v1 still lacks full transform, ownership, and signal
  semantics; these remain design work.
- Preserve Godot's useful workflow concepts while keeping Proteus node classes,
  serialized format, runtime, and assets original. Godot project and scene
  compatibility remains a separate post-alpha integration question.

### E4 — Engine scene vertical slice (after runtime contracts)

- Specify serialized node ownership/lifecycle, transforms, input, and resource
  rules before stabilizing scene files.
- Implement runtime parsing/loading for an empty `Node`, then `Node2D`, `Node3D`,
  and `Control` roots.
- Add texture/sprite and audio resource slices, with status tracked separately
  as configured, compiled, linked, packaged, emulator-tested, or hardware-tested.
- Connect the Editor hierarchy and inspector to Engine-owned scene data.
- Acceptance: save/reopen and runtime-load tests on Linux; console evidence only
  when each target backend supports the feature.

### E5 — Portlibs and export profiles

- Discover SDK-native packages as read-only dependencies and show their source
  roots and verification status.
- Add reviewed, pinned source recipes, dependency DAGs, isolated staging,
  ownership manifests, collision checks, uninstall, and rebuild before enabling
  a generic **Build Portlib** action.
- Add per-project Linux, Android, Wii U, and PS3 CMake profiles without embedding
  machine-specific paths in project metadata.
- Acceptance: link a consumer against each declared portlib; test architecture,
  provenance, failure cleanup, and target/hardware boundaries.

### E6 — Editor alpha and v1.0

- Keep the Workbench CLI/build services and Runtime alpha gates independently
  measurable; the Editor builds on them but does not replace them.
- Add dockable scene, inspector, asset, output, and SDK/portlib panels only as
  backed by working services.
- Publish component versions, manifest migration policy, attribution notices,
  reproducible commands, and per-platform evidence.
- Godot project loading, Godot editor plugins, `godot-cpp`, export templates,
  and platform packaging remain downstream after both alpha gates.

## Branch and merge sequence

The project/bootstrap and docking foundation are merged into `dev-beta`. The
current Editor/SDK/Portlibs workflow refinement is on
`feature/editor-workspace-ux`; merge it after the GUI build and docs review. Future
component branches should be based on the updated
`dev-beta` and merged one at a time in this order:

1. `feature/project-browser` — discovery, invalid-project diagnostics, and open
   workflow.
2. `feature/target-profiles` — project-local profile selection backed by the
   Toolchain and SDK Manager.
3. `feature/portlibs-manager` — reviewed recipe planning/build/ownership backed
   by Manager services.
4. `feature/scene-model` — Engine scene parser/runtime contracts before editor
   node authoring or viewport rendering.

For each branch, rebase or merge the current `dev-beta` only after preserving
the user's work, run the relevant focused tests, update verification evidence,
then merge that component before starting the next dependent branch. Never mark
compile/link success as emulator or hardware support.
