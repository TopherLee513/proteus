# Workbench UI audit

## Changes in this pass

- The default charcoal/red theme now gives input hover/active states, text
  selection, keyboard navigation, and resize grips distinct colors. Compact
  vector toolbar buttons now handle scene add/save and project build/run/export
  actions; hover or keyboard focus shows each action's name. Scene Tree
  controls move selected nodes between siblings, indent under the previous
  sibling, and outdent to the parent level. `Ctrl+S` saves the active scene.
- Dock settings live at `$XDG_CONFIG_HOME/proteus/editor.ini` or
  `~/.config/proteus/editor.ini`, outside project folders and the build tree.
- Existing `<workspace>/config/editor-layout.ini` settings are copied to the
  new location when no new settings file exists. The obsolete
  `editor-layout-v1` marker is removed only when its content matches the exact
  line Proteus wrote. Other files are left alone.
- The editor creates its default dock tree only when the versioned dockspace is
  missing. **Window → Restore Default Layout** is the explicit reset path.
- Project initialization is disabled for non-empty folders, so the user sees
  the existing warning without triggering a failed write. The file panel keeps
  the full path in a tooltip, and sorts names case-insensitively.
- The new-project form fills the available editor work area and centers a
  bounded-width, scrollable form.
- **Build and Export** is a dedicated modal with independent target SDK
  selection. Its combos and action buttons use the full content width to avoid
  clipping long platform labels and actions.
- Engine and project cache clearing are separate confirmed actions. Clearing
  removes that target's generated build directory; it preserves project source,
  installed Engine files, and SDK installations.
- Build Settings exposes opt-in Lua 5.4.9, Box2D 2.4.1, and Bullet 2.88 Engine
  dependencies. They remain off by default; enabling one passes the matching
  Engine CMake switch and FetchContent places the source in the Engine build's
  `_deps` directory. These choices currently last for the editor session and
  are not saved into `proteus.project`.

Dear ImGui stores dock positions and window state in its settings file. Its
maintainer recommends checking whether the dock node exists before building a
layout; rebuilding an existing node resets saved user positions. Proteus now
uses that pattern and keeps a reset command for recovery. See the [Dear ImGui
docking guide](https://github.com/ocornut/imgui/wiki/Docking) and the upstream
maintainer's [dock persistence guidance](https://github.com/ocornut/imgui/issues/5925).

## Remaining usability work

- Add a project picker with recent projects and clear **Open** / **Create**
  actions. Launching from a non-project working directory currently opens
  project setup directly.
- Turn Project Files into a navigable tree with search, file open, and asset
  previews. It currently lists only the project root.
- Replace the ImGui-drawn scene canvas with a live Engine-backed viewport. The
  current canvas shows a scaled scene preview and supports selecting and
  moving authored controls, but it does not instantiate the scene in the
  Engine or show decoded texture assets.
- Show SDK health as steps (path found, toolchain found, compiler probe passed,
  Engine built) and link each failed step to its relevant manager screen.
- Add persistent keyboard shortcuts and accessible action names for common
  project and build actions, plus a clear cancel action once the process
  runner supports safe cancellation. Toolbar tooltips currently communicate
  icon-only action names on hover and keyboard focus.

Keep project files separate from editor preferences and build state. Do not
present placeholder scene data as a working preview or mark an SDK ready from
path detection alone.
