#pragma once

#include "project.hpp"
#include "backend.hpp"
#include "imgui.h"

#include <cstddef>
#include <vector>

namespace proteus::gui {

using proteus::host::SceneDocument;

ImVec2 scene_vec2(const proteus::host::SceneNode& node, const char* key, ImVec2 fallback);

void draw_scene_preview(const SceneDocument& scene,
                        const std::vector<std::size_t>& selected,
                        ImVec2 origin, float scale, ImDrawList* draw,
                        std::vector<std::size_t>& clicked,
                        const std::filesystem::path& project_root,
                        GuiBackend& backend);

} // namespace proteus::gui
