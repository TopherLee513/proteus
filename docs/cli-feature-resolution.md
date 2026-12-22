# Project feature resolution CLI

The read-only command resolves requirements from a project's saved main scene
and checks direct target references in its root CMake file:

```sh
proteus features resolve \
  --project ~/dev/ProteusProjects/MyGame \
  --platform wiiu \
  --json
```

It validates `proteus.project`, loads the declared `main_scene`, reads the
project-root `CMakeLists.txt` when present, and calls the same resolver used by
the Workbench feature table. It does not configure CMake, execute project
scripts, fetch dependencies, or claim a successful build.

The output schema has `schema_version: 1`, project title/root/scene, selected
platform, `cmake_present`, `build_verified`, `diagnostics`, and a `features`
array. Each feature has stable `id`, display `label`, selected `target`,
`required`, `linked`, `verified`, and `status` fields.

| Status | Meaning |
| --- | --- |
| `unused` | The platform has a mapped target, but the saved scene does not require the feature. |
| `not_required` | The scene does not require the feature and no target is mapped for this platform. |
| `unsupported` | The scene requires the feature, but no target is mapped for this platform. |
| `missing` | The scene requires a mapped target, but the root CMake file does not link it directly. |
| `linked` | The root CMake file directly links the selected target. This is not a build result. |

`linked` recognizes qualified and unqualified names inside
`target_link_libraries(...)`; comments and unrelated strings do not count.
Declarations in subdirectory CMake files, aliases stored in variables, and
transitive dependency graphs are not resolved yet. `verified` is always false
in this command because persisted, fingerprinted build receipts are not
available to the CLI. Console link status is not hardware evidence.

CTest runs this command against `projects/project-manager` and checks the
NodeUI/input requirements and direct SDL2 target links. The report format is
intended for scripts and AI tools; schema changes must increment its version.
