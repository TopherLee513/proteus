# Scene validation CLI

The Workbench and external tools can validate a project's saved main scene
without configuring or executing its build scripts:

```sh
proteus scene validate --project ~/dev/ProteusProjects/MyGame --json
proteus scene validate --project /path/to/MyGame --scene scenes/menu.scene.json --json
```

The command first validates `proteus.project`, then loads the selected
project-relative scene with the same bounded loader used by the editor model.
It checks scene schema, node types and properties, stable node IDs, connection
NodePaths, and supported signal/method declarations. It does not check target
runtime behavior or compile the project.

Successful and invalid reports both use schema version 1. The response includes
`valid`, `project_root`, `project_title` when the manifest parsed,
`scene_path`, and `diagnostics`. A successful response also includes scene
schema version, root type/name, total node count, counts by node type, and
signal connection count. An invalid project or scene returns a nonzero exit
code and a `project_or_scene_invalid` diagnostic with the loader's message.

CTest validates the bundled Project Manager scene and copies it to a temporary
directory to verify that malformed JSON returns structured failure output.
