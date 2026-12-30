#pragma once

#include <proteus/scene.hpp>

#include <memory>
#include <string>

namespace proteus {

/**
 * Load Proteus scene schema version 1 from a JSON string.
 *
 * Supported runtime classes include Node, Node2D, Node3D, Control,
 * WiiUGamePadViewport, TextureRect, ColorRect, TabContainer, ItemList, Button, Label, AudioStreamPlayer, and
 * VideoStreamPlayer. Other editor node types fail with an explicit error.
 * The GamePad viewport is retained for display routing; non-Wii-U exports
 * should strip that subtree. String properties not consumed by these types
 * are retained in Node::properties. Relative media paths are resolved beneath
 * `resource_root`; parent traversal and absolute media paths are rejected.
 * Optional schema-v1 editor UUIDs are validated, checked for uniqueness, and
 * preserved as `Node::editor_id`; legacy documents without IDs remain valid.
 * ItemList's newline-delimited `items`, integer `selected`, and positive
 * `row_height` properties are validated during loading.
 */
std::unique_ptr<Node> load_scene_json(const std::string& json,
                                      std::string& error,
                                      const std::string& resource_root = {});

/** Read a bounded scene document from a file and load it with the same rules.
 * If `resource_root` is empty, project-relative resources resolve from the
 * scene file's parent directory. Pass a root explicitly to resolve them from
 * the project root instead.
 */
std::unique_ptr<Node> load_scene_json_file(const std::string& path,
                                           std::string& error,
                                           const std::string& resource_root = {});

} // namespace proteus
