#pragma once

namespace proteus::cli {

/** Initialize an empty project directory from the CLI argument vector. */
int initialize_project_command(int argc, char** argv);
/** Emit the JSON project feature report for the CLI argument vector. */
int resolve_features_command(int argc, char** argv);
/** Emit the JSON scene validation report for the CLI argument vector. */
int validate_scene_command(int argc, char** argv);
/** Emit the JSON project metadata and scene inspection for the CLI arguments. */
int inspect_project_command(int argc, char** argv);

} // namespace proteus::cli
