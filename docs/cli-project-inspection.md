# Project inspection CLI

Inspect project metadata and the declared main scene without configuring or
running project scripts:

```sh
proteus project inspect --project ~/dev/ProteusProjects/MyGame --json
proteus project inspect --project /path/to/MyGame --platform wiiu --json
```

The command validates `proteus.project` and its declared main scene. Its
versioned JSON response includes project identity, metadata, entry point,
asset roots, the scene root and schema, node counts by type, signal connection
count, and whether a root `CMakeLists.txt` exists. An optional `--platform`
adds the same feature rows as `proteus features resolve`.

`valid` describes manifest and main-scene parsing. A missing `CMakeLists.txt`
is reported as a diagnostic and does not make the project metadata invalid.
When feature rows are requested, `build_verified` is false because the CLI
does not read persistent build receipts. Invalid manifests or scenes return a
nonzero exit code and a `project_inspection_failed` diagnostic.

CTest checks the bundled Project Manager metadata and scene, optional feature
status, and structured output for a malformed manifest.
