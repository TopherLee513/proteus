#include "gui_helpers.hpp"

#include "imgui.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <cstring>
#include <utility>

namespace proteus::gui {

bool edit(const char* label, std::string& value, bool multi) {
    ImGui::PushID(&value);
    std::array<char, 16384> buffer{};
    std::strncpy(buffer.data(), value.c_str(), buffer.size() - 1);
    const bool changed = multi
        ? ImGui::InputTextMultiline(label, buffer.data(), buffer.size(), ImVec2(-1, 78))
        : ImGui::InputText(label, buffer.data(), buffer.size());
    if (changed) value = buffer.data();
    ImGui::PopID();
    return changed;
}

bool toolbar_icon_button(const char* id, const char* tooltip, ToolbarIcon icon, float width) {
    ImGui::PushID(id);
    const bool clicked = ImGui::Button("##toolbar-icon", ImVec2(width, ImGui::GetFrameHeight()));
    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();
    const ImVec2 center((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
    constexpr float half = 6.0f;
    constexpr float stroke = 1.8f;
    const ImU32 color = ImGui::GetColorU32(ImGuiCol_Text);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const auto line = [&](ImVec2 from, ImVec2 to) {
        draw->AddLine(from, to, color, stroke);
    };

    switch (icon) {
    case ToolbarIcon::Add:
        line(ImVec2(center.x - half, center.y), ImVec2(center.x + half, center.y));
        line(ImVec2(center.x, center.y - half), ImVec2(center.x, center.y + half));
        break;
    case ToolbarIcon::Save:
        draw->AddRect(ImVec2(center.x - half, center.y - half),
                      ImVec2(center.x + half, center.y + half), color, 1.0f, 0, stroke);
        line(ImVec2(center.x - 3.0f, center.y - half), ImVec2(center.x - 3.0f, center.y - 1.0f));
        line(ImVec2(center.x + 3.0f, center.y - half), ImVec2(center.x + 3.0f, center.y - 1.0f));
        draw->AddRect(ImVec2(center.x - 3.0f, center.y + 1.0f),
                      ImVec2(center.x + 3.0f, center.y + half), color, 0.0f, 0, 1.4f);
        break;
    case ToolbarIcon::Up:
    case ToolbarIcon::Down: {
        const float direction = icon == ToolbarIcon::Up ? -1.0f : 1.0f;
        const float tipY = center.y + direction * half;
        line(ImVec2(center.x, center.y - direction * half), ImVec2(center.x, tipY));
        line(ImVec2(center.x, tipY), ImVec2(center.x - 4.0f, tipY - direction * 3.0f));
        line(ImVec2(center.x, tipY), ImVec2(center.x + 4.0f, tipY - direction * 3.0f));
        break;
    }
    case ToolbarIcon::Indent:
    case ToolbarIcon::Outdent: {
        const float direction = icon == ToolbarIcon::Indent ? 1.0f : -1.0f;
        line(ImVec2(center.x - half, center.y - 4.0f), ImVec2(center.x + half, center.y - 4.0f));
        line(ImVec2(center.x - half, center.y + 4.0f), ImVec2(center.x + half, center.y + 4.0f));
        line(ImVec2(center.x + direction * 5.0f, center.y),
             ImVec2(center.x - direction * 3.0f, center.y));
        line(ImVec2(center.x - direction * 3.0f, center.y),
             ImVec2(center.x - direction * 0.5f, center.y - 3.0f));
        line(ImVec2(center.x - direction * 3.0f, center.y),
             ImVec2(center.x - direction * 0.5f, center.y + 3.0f));
        break;
    }
    case ToolbarIcon::Build:
        draw->AddRect(ImVec2(center.x - half, center.y - 4.0f),
                      ImVec2(center.x + half, center.y + 4.0f), color, 1.0f, 0, stroke);
        line(ImVec2(center.x - 3.0f, center.y - 1.0f), ImVec2(center.x + 3.0f, center.y - 1.0f));
        line(ImVec2(center.x - 3.0f, center.y + 2.0f), ImVec2(center.x + 1.0f, center.y + 2.0f));
        break;
    case ToolbarIcon::Run:
        draw->AddTriangleFilled(ImVec2(center.x - 4.0f, center.y - half),
                                ImVec2(center.x + half, center.y),
                                ImVec2(center.x - 4.0f, center.y + half), color);
        break;
    case ToolbarIcon::Export:
        draw->AddRect(ImVec2(center.x - half, center.y - 1.0f),
                      ImVec2(center.x + 5.0f, center.y + half), color, 0.0f, 0, stroke);
        line(ImVec2(center.x, center.y + 2.0f), ImVec2(center.x, center.y - half));
        line(ImVec2(center.x, center.y - half), ImVec2(center.x - 3.0f, center.y - 3.0f));
        line(ImVec2(center.x, center.y - half), ImVec2(center.x + 3.0f, center.y - 3.0f));
        break;
    }

    if (ImGui::IsItemHovered() || ImGui::IsItemFocused())
        ImGui::SetTooltip("%s", tooltip);
    ImGui::PopID();
    return clicked;
}

void apply_red_theme() {
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    auto& colors = style.Colors;
    colors[ImGuiCol_WindowBg] = ImVec4(.075f, .078f, .086f, 1.f);
    colors[ImGuiCol_ChildBg] = ImVec4(.060f, .063f, .070f, 1.f);
    colors[ImGuiCol_PopupBg] = ImVec4(.095f, .080f, .085f, .98f);
    colors[ImGuiCol_Border] = ImVec4(.55f, .13f, .16f, .72f);
    colors[ImGuiCol_BorderShadow] = ImVec4(.08f, .02f, .02f, .25f);
    colors[ImGuiCol_CheckMark] = ImVec4(1.f, .30f, .24f, 1.f);
    colors[ImGuiCol_SliderGrab] = ImVec4(.78f, .19f, .19f, 1.f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(1.f, .32f, .24f, 1.f);
    colors[ImGuiCol_Button] = ImVec4(.30f, .08f, .09f, 1.f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(.55f, .12f, .13f, 1.f);
    colors[ImGuiCol_ButtonActive] = ImVec4(.72f, .17f, .16f, 1.f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(.26f, .11f, .12f, 1.f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(.34f, .12f, .13f, 1.f);
    colors[ImGuiCol_Header] = ImVec4(.36f, .09f, .11f, 1.f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(.57f, .14f, .15f, 1.f);
    colors[ImGuiCol_HeaderActive] = ImVec4(.72f, .17f, .16f, 1.f);
    colors[ImGuiCol_Separator] = ImVec4(.34f, .12f, .14f, .8f);
    colors[ImGuiCol_SeparatorHovered] = ImVec4(.72f, .20f, .19f, 1.f);
    colors[ImGuiCol_SeparatorActive] = ImVec4(.92f, .26f, .22f, 1.f);
    colors[ImGuiCol_Tab] = ImVec4(.26f, .07f, .08f, 1.f);
    colors[ImGuiCol_TabHovered] = ImVec4(.68f, .15f, .16f, 1.f);
    colors[ImGuiCol_TabActive] = ImVec4(.45f, .11f, .12f, 1.f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(.17f, .06f, .07f, 1.f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(.31f, .09f, .10f, 1.f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(.32f, .07f, .08f, 1.f);
    colors[ImGuiCol_NavHighlight] = ImVec4(1.f, .34f, .27f, 1.f);
    colors[ImGuiCol_ResizeGrip] = ImVec4(.58f, .14f, .15f, .55f);
    colors[ImGuiCol_ResizeGripHovered] = ImVec4(.82f, .22f, .19f, .78f);
    colors[ImGuiCol_ResizeGripActive] = ImVec4(1.f, .34f, .27f, 1.f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(.55f, .14f, .16f, .62f);
    style.WindowPadding = ImVec2(10.f, 9.f);
    style.FramePadding = ImVec2(7.f, 5.f);
    style.ItemSpacing = ImVec2(8.f, 7.f);
    style.WindowRounding = 5.f;
    style.WindowBorderSize = 1.f;
    style.FrameRounding = 3.f;
    style.ScrollbarRounding = 4.f;
    style.GrabMinSize = 12.f;
}

std::string profile_key(const host::Profile& profile) {
    return profile.platform + "\n" + profile.sdk + "\n" + profile.toolchain + "\n" +
        profile.c_compiler + "\n" + profile.cxx_compiler + "\n" + profile.environment;
}

void feature_dot(bool enabled, const std::string& tooltip) {
    const ImVec2 position = ImGui::GetCursorScreenPos();
    const ImVec2 center(position.x + 6.0f, position.y + ImGui::GetFrameHeight() * 0.5f);
    const ImU32 color = enabled ? IM_COL32(104, 205, 132, 255) : IM_COL32(190, 78, 72, 255);
    ImGui::GetWindowDrawList()->AddCircleFilled(center, 4.0f, color, 12);
    ImGui::Dummy(ImVec2(12.0f, ImGui::GetFrameHeight()));
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tooltip.c_str());
}

std::string project_build_name(const host::fs::path& root) {
    std::string name;
    for (const unsigned char c : root.filename().string()) {
        if (std::isalnum(c)) name.push_back(static_cast<char>(std::tolower(c)));
        else if (!name.empty() && name.back() != '-') name.push_back('-');
    }
    while (!name.empty() && name.back() == '-') name.pop_back();
    return name.empty() ? "proteus-project" : name;
}

std::string folded_name(const host::fs::path& path) {
    auto name = path.filename().string();
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return name;
}

const char* default_child_node_type(const host::SceneNode& parent) {
    if (parent.type == "Control" || parent.type == "Panel" || parent.type == "TabContainer" ||
        parent.type == "ScrollBox" || parent.type == "TextureRect" || parent.type == "Button" ||
        parent.type == "CheckBox" || parent.type == "Label" || parent.type == "LineEdit" ||
        parent.type == "WiiUGamePadViewport") return "Control";
    if (parent.type == "Node3D" || parent.type == "MeshInstance3D" ||
        parent.type == "Camera3D" || parent.type == "DirectionalLight3D") return "Node3D";
    return "Node2D";
}

const std::array<const char*, 5>& editor_targets() {
    static const std::array<const char*, 5> targets{{"linux", "android", "wii", "wiiu", "ps3"}};
    return targets;
}

bool engine_installed(const host::Workspace& workspace, const host::Profile& profile,
                      const std::string& android_abi) {
    const auto prefix = workspace.prefix(profile, android_abi);
    return host::fs::is_regular_file(prefix / "include/proteus/core.h") &&
        host::fs::is_regular_file(prefix / "lib/libproteus-engine.a") &&
        host::fs::is_regular_file(prefix / "lib/cmake/ProteusEngine/ProteusEngineConfig.cmake");
}

host::SceneNode* scene_node_at(host::SceneDocument& scene, const std::vector<std::size_t>& path) {
    host::SceneNode* node = &scene.root;
    for (const auto index : path) {
        if (index >= node->children.size()) return nullptr;
        node = &node->children[index];
    }
    return node;
}

const host::SceneNode* scene_node_at(const host::SceneDocument& scene,
                                     const std::vector<std::size_t>& path) {
    const host::SceneNode* node = &scene.root;
    for (const auto index : path) {
        if (index >= node->children.size()) return nullptr;
        node = &node->children[index];
    }
    return node;
}

bool can_move_scene_node(const host::SceneDocument& scene,
                         const std::vector<std::size_t>& path, SceneNodeMove move) {
    if (path.empty()) return false;
    auto parentPath = path;
    const auto index = parentPath.back();
    parentPath.pop_back();
    const auto* parent = scene_node_at(scene, parentPath);
    if (!parent || index >= parent->children.size()) return false;
    switch (move) {
    case SceneNodeMove::Up: return index > 0;
    case SceneNodeMove::Down: return index + 1 < parent->children.size();
    case SceneNodeMove::Indent: return index > 0;
    case SceneNodeMove::Outdent: return path.size() > 1;
    }
    return false;
}

bool move_scene_node(host::SceneDocument& scene, std::vector<std::size_t>& path,
                     SceneNodeMove move) {
    if (!can_move_scene_node(scene, path, move)) return false;
    auto parentPath = path;
    auto index = parentPath.back();
    parentPath.pop_back();
    auto* parent = scene_node_at(scene, parentPath);
    if (!parent) return false;

    switch (move) {
    case SceneNodeMove::Up:
        std::swap(parent->children[index], parent->children[index - 1]);
        path.back() = index - 1;
        return true;
    case SceneNodeMove::Down:
        std::swap(parent->children[index], parent->children[index + 1]);
        path.back() = index + 1;
        return true;
    case SceneNodeMove::Indent: {
        auto node = std::move(parent->children[index]);
        parent->children.erase(parent->children.begin() + static_cast<std::ptrdiff_t>(index));
        auto& previous = parent->children[index - 1];
        previous.children.push_back(std::move(node));
        path.back() = index - 1;
        path.push_back(previous.children.size() - 1);
        return true;
    }
    case SceneNodeMove::Outdent: {
        const auto insertionIndex = parentPath.back() + 1;
        auto grandparentPath = parentPath;
        grandparentPath.pop_back();
        auto* grandparent = scene_node_at(scene, grandparentPath);
        if (!grandparent || insertionIndex > grandparent->children.size()) return false;
        auto node = std::move(parent->children[index]);
        parent->children.erase(parent->children.begin() + static_cast<std::ptrdiff_t>(index));
        grandparent->children.insert(grandparent->children.begin() +
                                         static_cast<std::ptrdiff_t>(insertionIndex),
                                     std::move(node));
        path = std::move(grandparentPath);
        path.push_back(insertionIndex);
        return true;
    }
    }
    return false;
}

} // namespace proteus::gui
