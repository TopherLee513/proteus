# ProteusSDK Editor and component roadmap

This roadmap tracks the early ProteusSDK Editor shell and the product layers it
connects. `feature/editor-screen` implemented project metadata/bootstrap and
the initial Editor UI. The active `feature/editor-docking` slice separates the
Editor workspace and adds rearrangeable panels and settings windows. This
preview does not waive the
Runtime or Workbench alpha gates, establish scene-rendering support, or begin
Godot integration.

The UI uses Godot Editor as a workflow reference. Licensing and reuse boundaries
are documented in [Godot licensing and design boundaries](godot-licensing.md).

## Product responsibilities

| Component | Editor responsibility | Current state |
| --- | --- | --- |
| Proteus Engine | Runtime libraries, C ABI, SDL2 services, scene/resource loading, rendering backends | Starter app links the Engine core and reports its version. The generated empty scene is data only; Engine scene loading and Editor viewport are not implemented. |
| Proteus Toolchain | Select compiler/SDK, isolate target dependencies, configure target build and packaging profile | Existing CMake dispatcher supports Linux, Wii, Wii U, and PS3 evidence. The Editor selects a Workbench SDK profile but does not yet persist project export profiles. |
| Proteus Manager | Shared manifest, project, SDK, portlib, process, build, and artifact services for CLI and GUI | `proteus --init`, manifest load/save/validation, and `engine-project-build` are implemented. Discovery/browser, structured project JSON output, and transactional source portlib builds remain open. |
| Portlibs Manager | Resolve target SDK packages and Proteus-managed recipes | SDK-native roots and inventory exist. Generic recipe planning/build/install is incomplete; the Editor links to existing inventory/catalog operations without claiming recipe builds. |
| ProteusSDK Editor | Project setup, file/tree panels, scene editing, inspectors, viewport, build/output flow | Initial project wizard and Editor tab are implemented and compiled. Interactive verification and actual scene previews remain open. |

## E1.5 — Dockable Editor workspace (current)

- Make the project Editor a workspace separate from SDK Manager.
- Enable Dear ImGui docking using a pinned upstream docking tag; users can move,
  resize, dock, and tab the Project Files, Scene Tree, Viewport, Inspector, and
  Output windows.
- Close Output to reclaim its dock area for the Viewport and restore it from
  **Window → Output**. Persist layout in the Proteus workspace, not the project.
- Add Project and Build Settings windows and retain SDK Manager as a separate
  screen under Managers.
- Acceptance: GUI compiles against the pinned docking dependency, settings
  dialogs open independently, and the layout persists after restart. Interactive
  docking and resize behavior still needs a manual GUI check.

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
- Keep the viewport visibly unavailable until Engine scene loading and rendering
  are implemented; do not present a fake running preview.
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

### E3 — Engine scene vertical slice (after runtime contracts)

- Specify serialized node ownership/lifecycle, transforms, input, and resource
  rules before stabilizing scene files.
- Implement runtime parsing/loading for an empty `Node`, then `Node2D`, `Node3D`,
  and `Control` roots.
- Add texture/sprite and audio resource slices, with status tracked separately
  as configured, compiled, linked, packaged, emulator-tested, or hardware-tested.
- Connect the Editor hierarchy and inspector to Engine-owned scene data.
- Acceptance: save/reopen and runtime-load tests on Linux; console evidence only
  when each target backend supports the feature.

### E4 — Portlibs and export profiles

- Discover SDK-native packages as read-only dependencies and show their source
  roots and verification status.
- Add reviewed, pinned source recipes, dependency DAGs, isolated staging,
  ownership manifests, collision checks, uninstall, and rebuild before enabling
  a generic **Build Portlib** action.
- Add per-project Linux, Android, Wii U, and PS3 CMake profiles without embedding
  machine-specific paths in project metadata.
- Acceptance: link a consumer against each declared portlib; test architecture,
  provenance, failure cleanup, and target/hardware boundaries.

### E5 — Editor alpha and v1.0

- Keep the Workbench CLI/build services and Runtime alpha gates independently
  measurable; the Editor builds on them but does not replace them.
- Add dockable scene, inspector, asset, output, and SDK/portlib panels only as
  backed by working services.
- Publish component versions, manifest migration policy, attribution notices,
  reproducible commands, and per-platform evidence.
- Godot project loading, Godot editor plugins, `godot-cpp`, export templates,
  and platform packaging remain downstream after both alpha gates.

## Branch and merge sequence

The project/bootstrap vertical slice is merged from `feature/editor-screen`
into `dev-beta`. The active dockable workspace slice is on
`feature/editor-docking`; merge it after the GUI build and docs review. Future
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
