#pragma once

#include "project.hpp"

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace proteus::gui {

/** Frame-scoped state needed by the ImGui scene Inspector. */
struct SceneInspectorContext {
    bool& visible;
    proteus::host::SceneDocument& scene;
    std::vector<std::size_t>& selected_node_path;
    std::function<void()> mark_scene_changed;
    std::string& status;
    proteus::host::ProjectMetadata& metadata;
    std::string& selected_file;
    proteus::host::fs::path& project_root;
    std::string*& browse_target;
    bool& browse_store_project_relative;
    bool& browse_quick_select;
    std::string& browse_filter;
    bool& folder;
    std::string& browse;
    bool& browse_popup_requested;
    bool& browse_popup_open;
    std::string& new_connection_signal;
    std::string& new_connection_target_path;
    bool& show_project_settings;
};

/** Draw the node properties, serialized signal connections, and project summary. */
void draw_scene_inspector(SceneInspectorContext& context);

} // namespace proteus::gui
