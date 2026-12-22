#pragma once

#include "host.hpp"
#include "scene_inspector.hpp"

#include <array>
#include <string>
#include <vector>

namespace proteus::gui {

enum class ToolbarIcon { Add, Save, Up, Down, Indent, Outdent, Build, Run, Export };
enum class SceneNodeMove { Up, Down, Indent, Outdent };

bool edit(const char* label, std::string& value, bool multi = false);
bool toolbar_icon_button(const char* id, const char* tooltip, ToolbarIcon icon,
                         float width = 30.0f);
void apply_red_theme();
std::string profile_key(const host::Profile& profile);
void feature_dot(bool enabled, const std::string& tooltip);
std::string project_build_name(const host::fs::path& root);
std::string folded_name(const host::fs::path& path);
const char* default_child_node_type(const host::SceneNode& parent);
const std::array<const char*, 5>& editor_targets();
bool engine_installed(const host::Workspace& workspace, const host::Profile& profile,
                      const std::string& android_abi = {});
host::SceneNode* scene_node_at(host::SceneDocument& scene, const std::vector<std::size_t>& path);
const host::SceneNode* scene_node_at(const host::SceneDocument& scene,
                                     const std::vector<std::size_t>& path);
bool can_move_scene_node(const host::SceneDocument& scene, const std::vector<std::size_t>& path,
                         SceneNodeMove move);
bool move_scene_node(host::SceneDocument& scene, std::vector<std::size_t>& path,
                     SceneNodeMove move);

} // namespace proteus::gui
