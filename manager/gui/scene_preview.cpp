#include "scene_preview.hpp"
#include "imgui.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace proteus::gui {
using proteus::host::SceneNode;
ImVec2 scene_vec2(const SceneNode& node, const char* key, ImVec2 fallback) {
    const auto found = node.properties.find(key);
    if (found == node.properties.end()) return fallback;
    ImVec2 value = fallback;
    if (std::sscanf(found->second.c_str(), "%f,%f", &value.x, &value.y) != 2)
        return fallback;
    return value;
}

namespace {
bool is_preview_control(const SceneNode& node) {
    return node.type == "Control" || node.type == "Panel" || node.type == "ColorRect" || node.type == "Button" || node.type == "CheckBox" ||
        node.type == "Label" || node.type == "LineEdit" || node.type == "TextureRect" ||
        node.type == "Sprite2D" || node.type == "TabContainer" || node.type == "ItemList" ||
        node.type == "HBoxContainer" || node.type == "VBoxContainer";
}

bool is_visible(const SceneNode& node) {
    const auto found = node.properties.find("visible");
    return found == node.properties.end() || found->second != "false";
}

bool property_enabled(const SceneNode& node, const char* key) {
    const auto found = node.properties.find(key);
    return found != node.properties.end() && found->second == "true";
}

ImU32 scene_color(const SceneNode& node, const char* key, ImU32 fallback) {
    const auto found = node.properties.find(key);
    if (found == node.properties.end()) return fallback;
    float values[4]{1, 1, 1, 1};
    if (std::sscanf(found->second.c_str(), "%f,%f,%f,%f",
            &values[0], &values[1], &values[2], &values[3]) != 4) return fallback;
    for (float& value : values) value = std::clamp(value, 0.0f, 1.0f);
    return IM_COL32(static_cast<int>(values[0] * 255), static_cast<int>(values[1] * 255),
        static_cast<int>(values[2] * 255), static_cast<int>(values[3] * 255));
}

bool project_resource_path(const std::filesystem::path& root,
                           const std::filesystem::path& relative,
                           std::filesystem::path& resolved) {
    if (relative.empty() || relative.is_absolute()) return false;
    const auto normalized = relative.lexically_normal();
    if (normalized.empty() || *normalized.begin() == "..") return false;
    std::error_code error;
    const auto canonical_root = std::filesystem::weakly_canonical(root, error);
    if (error) return false;
    resolved = std::filesystem::weakly_canonical(canonical_root / normalized, error);
    if (error) return false;
    const auto inside = resolved.lexically_relative(canonical_root);
    return !inside.empty() && *inside.begin() != "..";
}

ImVec2 scene_minimum_size(const SceneNode& node) {
    ImVec2 size = scene_vec2(node, "size", ImVec2(0, 0));
    const ImVec2 custom = scene_vec2(node, "custom_minimum_size", ImVec2(0, 0));
    size.x = std::max(0.0f, std::max(size.x, custom.x));
    size.y = std::max(0.0f, std::max(size.y, custom.y));
    if (node.type != "HBoxContainer" && node.type != "VBoxContainer") return size;

    float padding = 8.0f, separation = 8.0f;
    if (const auto value = node.properties.find("padding"); value != node.properties.end())
        std::sscanf(value->second.c_str(), "%f", &padding);
    if (const auto value = node.properties.find("separation"); value != node.properties.end())
        std::sscanf(value->second.c_str(), "%f", &separation);
    padding = std::max(0.0f, padding);
    separation = std::max(0.0f, separation);
    float main = 0.0f, cross = 0.0f;
    std::size_t count = 0;
    for (const auto& child : node.children) {
        if (!is_visible(child) || child.type == "Node" || child.type == "Node2D" || child.type == "Node3D")
            continue;
        const ImVec2 child_size = scene_minimum_size(child);
        main += node.type == "VBoxContainer" ? child_size.y : child_size.x;
        cross = std::max(cross, node.type == "VBoxContainer" ? child_size.x : child_size.y);
        ++count;
    }
    if (count > 1) main += separation * static_cast<float>(count - 1);
    main += padding * 2.0f;
    cross += padding * 2.0f;
    if (node.type == "VBoxContainer") {
        size.x = std::max(size.x, cross);
        size.y = std::max(size.y, main);
    } else {
        size.x = std::max(size.x, main);
        size.y = std::max(size.y, cross);
    }
    return size;
}


} // namespace

void draw_scene_preview(const SceneDocument& scene, const std::vector<std::size_t>& selected,
                        ImVec2 origin, float scale, ImDrawList* draw,
                        std::vector<std::size_t>& clicked,
                        const std::filesystem::path& project_root, GuiBackend& backend) {
    struct Hit { std::vector<std::size_t> path; ImVec2 min; ImVec2 max; int depth; };
    std::vector<Hit> hits;
    auto color = [](ImU32 c) { return c; };
    auto visit = [&](auto&& self, const SceneNode& node, std::vector<std::size_t>& path,
                     ImVec2 parent, int depth, bool hasLayoutRect,
                     ImVec2 layoutPosition, ImVec2 layoutSize) -> void {
        if (!is_visible(node)) return;
        const ImVec2 position = scene_vec2(node, "position", ImVec2(0, 0));
        ImVec2 size = scene_vec2(node, "size", ImVec2(0, 0));
        if (node.type == "HBoxContainer" || node.type == "VBoxContainer")
            size = scene_minimum_size(node);
        if (node.type == "Control") size = ImVec2(640, 360);
        else if (node.type == "TabContainer") size = size.x > 0 && size.y > 0 ? size : ImVec2(360, 220);
        else if (node.type == "ItemList") size = size.x > 0 && size.y > 0 ? size : ImVec2(240, 180);
        else if (size.x <= 0 || size.y <= 0) {
            if (node.type == "Button" || node.type == "CheckBox") size = ImVec2(180, 42);
            else if (node.type == "Label") size = ImVec2(220, 28);
            else if (node.type == "LineEdit") size = ImVec2(240, 38);
            else if (node.type == "TextureRect" || node.type == "Sprite2D") size = ImVec2(96, 96);
            else size = ImVec2(76, 38);
        }
        ImVec2 minimum(parent.x + position.x * scale, parent.y + position.y * scale);
        if (hasLayoutRect) {
            minimum = layoutPosition;
            size = layoutSize;
        }
        const ImVec2 maximum(minimum.x + size.x * scale, minimum.y + size.y * scale);
        if (is_preview_control(node)) {
            hits.push_back({path, minimum, maximum, depth});
            if (node.type != "Control") {
                ImU32 fill = IM_COL32(90, 42, 45, 255);
                if (node.type == "Panel") fill = IM_COL32(35, 27, 31, 245);
                else if (node.type == "ColorRect") fill = scene_color(node, "color", IM_COL32(204, 51, 64, 255));
                else if (node.type == "HBoxContainer" || node.type == "VBoxContainer") fill = IM_COL32(31, 28, 32, 245);
                else if (node.type == "CheckBox") fill = IM_COL32(34, 32, 36, 225);
                else if (node.type == "Label") fill = IM_COL32(42, 40, 43, 200);
                else if (node.type == "LineEdit") fill = IM_COL32(28, 30, 35, 255);
                else if (node.type == "TextureRect" || node.type == "Sprite2D") fill = IM_COL32(50, 76, 91, 255);
                ImTextureID image{};
                if(node.type=="TextureRect"){
                    const auto resource=node.properties.find("texture");
                    if(resource!=node.properties.end()&&!resource->second.empty()){
                        std::filesystem::path resolved;
                        if(project_resource_path(project_root,
                                std::filesystem::path(resource->second),resolved))
                            image=backend.preview_texture(resolved);
                    }
                }
                if(image!=ImTextureID{}) draw->AddImage(image,minimum,maximum);
                else draw->AddRectFilled(minimum, maximum, color(fill), 3.0f * scale);
                draw->AddRect(minimum, maximum, IM_COL32(191, 63, 68, 230), 3.0f * scale, 0, 1.0f);
                if (node.type == "TabContainer" && !node.children.empty()) {
                    int current = 0;
                    if (const auto found = node.properties.find("current_tab"); found != node.properties.end())
                        std::sscanf(found->second.c_str(), "%d", &current);
                    current = std::clamp(current, 0, static_cast<int>(node.children.size()) - 1);
                    float header = 28.0f;
                    if (const auto found = node.properties.find("tab_bar_height"); found != node.properties.end())
                        std::sscanf(found->second.c_str(), "%f", &header);
                    header = std::clamp(header, 0.0f, size.y);
                    for (std::size_t tab = 0; tab < node.children.size(); ++tab) {
                        const float left = minimum.x + size.x * scale * static_cast<float>(tab) / node.children.size();
                        const float right = minimum.x + size.x * scale * static_cast<float>(tab + 1) / node.children.size();
                        const ImVec2 tab_min(left, minimum.y);
                        const ImVec2 tab_max(right, minimum.y + header * scale);
                        draw->AddRectFilled(tab_min, tab_max, tab == static_cast<std::size_t>(current)
                            ? IM_COL32(190, 48, 54, 255) : IM_COL32(36, 30, 34, 255), 2.0f * scale);
                        draw->AddText(ImVec2(left + 6.0f * scale, minimum.y + 5.0f * scale),
                            IM_COL32(245, 235, 230, 255), node.children[tab].name.c_str());
                    }
                }
                if (node.type == "ItemList") {
                    const auto items = node.properties.find("items");
                    int selected = -1;
                    float rowHeight = 32.0f;
                    if (const auto value = node.properties.find("selected"); value != node.properties.end())
                        std::sscanf(value->second.c_str(), "%d", &selected);
                    if (const auto value = node.properties.find("row_height"); value != node.properties.end())
                        std::sscanf(value->second.c_str(), "%f", &rowHeight);
                    rowHeight = std::max(1.0f, rowHeight) * scale;
                    draw->PushClipRect(minimum, maximum, true);
                    if (items != node.properties.end() && !items->second.empty()) {
                        std::size_t start = 0;
                        std::size_t index = 0;
                        while (start <= items->second.size()) {
                            const auto end = items->second.find('\n', start);
                            const std::string line = items->second.substr(start,
                                end == std::string::npos ? std::string::npos : end - start);
                            const float top = minimum.y + static_cast<float>(index) * rowHeight;
                            if (top >= maximum.y) break;
                            const ImU32 rowColor = static_cast<int>(index) == selected
                                ? IM_COL32(112, 33, 40, 255) : IM_COL32(37, 38, 42, 245);
                            draw->AddRectFilled(ImVec2(minimum.x, top),
                                ImVec2(maximum.x, std::min(maximum.y, top + rowHeight)), rowColor);
                            draw->AddText(ImVec2(minimum.x + 7.0f * scale, top + 3.0f * scale),
                                IM_COL32(238, 235, 231, 255), line.c_str());
                            ++index;
                            if (end == std::string::npos) break;
                            start = end + 1;
                        }
                    }
                    draw->PopClipRect();
                }
                std::string title = node.name;
                if (const auto text = node.properties.find("text"); text != node.properties.end() && !text->second.empty())
                    title = text->second;
                else if (const auto hint = node.properties.find("placeholder"); hint != node.properties.end() && !hint->second.empty())
                    title = hint->second;
                const float inset = 7.0f * scale;
                ImVec2 text_position(minimum.x + inset, minimum.y + inset);
                if (node.type == "CheckBox") {
                    const float side = std::min(18.0f * scale, std::max(0.0f, size.y * scale - 2.0f * inset));
                    const ImVec2 square_min(minimum.x + inset, minimum.y + (size.y * scale - side) * 0.5f);
                    const ImVec2 square_max(square_min.x + side, square_min.y + side);
                    draw->AddRectFilled(square_min, square_max, IM_COL32(20, 22, 26, 255), 2.0f * scale);
                    draw->AddRect(square_min, square_max, IM_COL32(225, 218, 211, 255), 2.0f * scale,
                                  0, std::max(1.0f, scale));
                    const auto checked = node.properties.find("checked");
                    if (checked != node.properties.end() && checked->second == "true") {
                        const ImU32 accent = IM_COL32(235, 72, 63, 255);
                        const float inset_mark = std::max(2.0f * scale, side * 0.22f);
                        draw->AddLine(ImVec2(square_min.x + inset_mark, square_min.y + side * 0.55f),
                                      ImVec2(square_min.x + side * 0.44f, square_max.y - inset_mark), accent,
                                      std::max(1.5f, 2.0f * scale));
                        draw->AddLine(ImVec2(square_min.x + side * 0.44f, square_max.y - inset_mark),
                                      ImVec2(square_max.x - inset_mark, square_min.y + inset_mark), accent,
                                      std::max(1.5f, 2.0f * scale));
                    }
                    text_position.x = square_max.x + 6.0f * scale;
                    text_position.y = minimum.y + (size.y * scale - ImGui::GetTextLineHeight()) * 0.5f;
                }
                draw->AddText(text_position, IM_COL32(245, 235, 230, 255), title.c_str());
                if ((node.type == "TextureRect" && image==ImTextureID{}) || node.type == "Sprite2D") {
                    draw->AddLine(minimum, maximum, IM_COL32(150, 192, 206, 190), 1.0f);
                    draw->AddLine(ImVec2(minimum.x, maximum.y), ImVec2(maximum.x, minimum.y), IM_COL32(150, 192, 206, 190), 1.0f);
                }
            }
        }
        std::size_t firstChild = 0;
        std::size_t lastChild = node.children.size();
        if (node.type == "TabContainer" && !node.children.empty()) {
            int current = 0;
            if (const auto found = node.properties.find("current_tab"); found != node.properties.end())
                std::sscanf(found->second.c_str(), "%d", &current);
            current = std::clamp(current, 0, static_cast<int>(node.children.size()) - 1);
            firstChild = static_cast<std::size_t>(current);
            lastChild = firstChild + 1;
        }
        if (node.type == "HBoxContainer" || node.type == "VBoxContainer") {
            float padding = 8.0f, separation = 8.0f;
            const bool vertical = node.type == "VBoxContainer";
            std::string mainAlignment = "begin";
            std::string crossAlignment = "fill";
            if (const auto value = node.properties.find("padding"); value != node.properties.end())
                std::sscanf(value->second.c_str(), "%f", &padding);
            if (const auto value = node.properties.find("separation"); value != node.properties.end())
                std::sscanf(value->second.c_str(), "%f", &separation);
            padding = std::max(0.0f, padding);
            separation = std::max(0.0f, separation);
            if (const auto value = node.properties.find("main_alignment"); value != node.properties.end())
                mainAlignment = value->second;
            if (const auto value = node.properties.find("cross_alignment"); value != node.properties.end())
                crossAlignment = value->second;
            else if (const auto value = node.properties.find("fill_cross_axis");
                     value != node.properties.end() && value->second == "false")
                crossAlignment = "begin";

            struct PreviewChild { std::size_t index; ImVec2 minimum; bool expands; };
            std::vector<PreviewChild> children;
            for (std::size_t index = firstChild; index < lastChild; ++index) {
                const auto& child = node.children[index];
                if (!is_visible(child) || child.type == "Node" || child.type == "Node2D" || child.type == "Node3D")
                    continue;
                ImVec2 minimumSize = scene_minimum_size(child);
                if (minimumSize.x <= 0 || minimumSize.y <= 0) {
                    if (child.type == "Button") minimumSize = ImVec2(std::max(minimumSize.x, 144.0f), std::max(minimumSize.y, 44.0f));
                    else if (child.type == "CheckBox") minimumSize = ImVec2(std::max(minimumSize.x, 160.0f), std::max(minimumSize.y, 36.0f));
                    else if (child.type == "Label") minimumSize = ImVec2(std::max(minimumSize.x, 160.0f), std::max(minimumSize.y, 32.0f));
                    else if (child.type == "LineEdit") minimumSize = ImVec2(std::max(minimumSize.x, 200.0f), std::max(minimumSize.y, 40.0f));
                    else minimumSize = ImVec2(std::max(minimumSize.x, 160.0f), std::max(minimumSize.y, 48.0f));
                }
                children.push_back({index, minimumSize,
                    property_enabled(child, vertical ? "expand_vertical" : "expand_horizontal")});
            }
            float minimumMain = 0.0f;
            std::size_t expandCount = 0;
            for (const auto& child : children) {
                minimumMain += vertical ? child.minimum.y : child.minimum.x;
                if (child.expands) ++expandCount;
            }
            const float availableMain = std::max(0.0f, (vertical ? size.y : size.x) - 2.0f * padding);
            const float availableCross = std::max(0.0f, (vertical ? size.x : size.y) - 2.0f * padding);
            const float gaps = children.size() > 1 ? separation * static_cast<float>(children.size() - 1) : 0.0f;
            const float unused = std::max(0.0f, availableMain - minimumMain - gaps);
            const float expandShare = expandCount ? unused / static_cast<float>(expandCount) : 0.0f;
            float cursor = padding;
            float actualSeparation = separation;
            if (!expandCount) {
                if (mainAlignment == "center") cursor += unused * 0.5f;
                else if (mainAlignment == "end") cursor += unused;
                else if (mainAlignment == "space_between" && children.size() > 1)
                    actualSeparation += unused / static_cast<float>(children.size() - 1);
            }
            if (crossAlignment == "fill" && node.properties.count("fill_cross_axis") &&
                node.properties.at("fill_cross_axis") == "false")
                crossAlignment = "begin";
            for (std::size_t index = firstChild; index < lastChild; ++index) {
                const auto& child = node.children[index];
                if (!is_visible(child)) continue;
                if (child.type == "Node" || child.type == "Node2D" || child.type == "Node3D") {
                    path.push_back(index);
                    self(self, child, path, minimum, depth + 1, false, {}, {});
                    path.pop_back();
                    continue;
                }
                const auto metric = std::find_if(children.begin(), children.end(),
                    [index](const PreviewChild& entry) { return entry.index == index; });
                if (metric == children.end()) continue;
                ImVec2 layoutSize = metric->minimum;
                ImVec2 layoutPosition{};
                const float childMain = (vertical ? metric->minimum.y : metric->minimum.x) +
                    (metric->expands ? expandShare : 0.0f);
                const float childCrossMinimum = vertical ? metric->minimum.x : metric->minimum.y;
                const float childCross = crossAlignment == "fill"
                    ? std::max(childCrossMinimum, availableCross) : childCrossMinimum;
                const float crossFree = std::max(0.0f, availableCross - childCross);
                float crossOffset = 0.0f;
                if (crossAlignment == "center") crossOffset = crossFree * 0.5f;
                else if (crossAlignment == "end") crossOffset = crossFree;
                if (node.type == "VBoxContainer") {
                    layoutSize.x = childCross;
                    layoutSize.y = childMain;
                    layoutPosition = ImVec2(minimum.x + (padding + crossOffset) * scale,
                        minimum.y + cursor * scale);
                    cursor += childMain + actualSeparation;
                } else {
                    layoutSize.x = childMain;
                    layoutSize.y = childCross;
                    layoutPosition = ImVec2(minimum.x + cursor * scale,
                        minimum.y + (padding + crossOffset) * scale);
                    cursor += childMain + actualSeparation;
                }
                path.push_back(index);
                self(self, child, path, parent, depth + 1, true, layoutPosition,
                     layoutSize);
                path.pop_back();
            }
        } else {
            for (std::size_t index = firstChild; index < lastChild; ++index) {
                path.push_back(index);
                self(self, node.children[index], path,
                     node.type == "Control" || node.type == "Panel" || node.type == "TabContainer"
                        ? minimum : parent, depth + 1, false, {}, {});
                path.pop_back();
            }
        }
    };
    std::vector<std::size_t> path;
    visit(visit, scene.root, path, origin, 0, false, {}, {});
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    int bestDepth = -1;
    for (const auto& hit : hits) {
        if (mouse.x >= hit.min.x && mouse.x <= hit.max.x && mouse.y >= hit.min.y && mouse.y <= hit.max.y && hit.depth >= bestDepth) {
            bestDepth = hit.depth;
            clicked = hit.path;
        }
        if (hit.path == selected && !hit.path.empty())
            draw->AddRect(hit.min, hit.max, IM_COL32(255, 196, 91, 255), 4.0f * scale, 0, 2.0f);
    }
}

} // namespace proteus::gui
