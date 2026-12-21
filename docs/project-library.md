# Proteus Project Library

Proteus projects live in folders that contain `proteus.project` at the root.
The default library location is `~/dev/ProteusProjects`; the user may choose a
different folder. The choice is saved in the workspace as
`project-library.path`.

`Proteus::project-library` is a reusable host-side C++ library with no ImGui or
SDL dependency. `scan_project_library()` inspects direct child folders,
ignores hidden folders, validates each manifest, keeps invalid entries with an
error message for the UI, and returns entries sorted by folder name. Nested
folders are not searched. The current Workbench presents this service in its
Project Library window and opens a selected valid project in the existing
Editor screen.

The next Project Manager GUI can use this library without depending on the
current ImGui frontend. Its first screen should create or open projects,
display title/version/author, and let the user change the library root. SDK
Manager services and the Godot-style Editor remain separate later expansions.

The static library is installed with the Manager artifacts, but a relocatable
`ProteusManager` CMake package for third-party GUI projects is still pending.
