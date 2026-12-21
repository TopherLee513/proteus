#include "scene_inspector.hpp"

#include "imgui.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <utility>

namespace proteus::gui {
namespace {
using namespace proteus::host;

bool edit(const char* label, std::string& value, bool multi = false) {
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

bool edit_vec2(const char* label, std::string& serialized) {
    float values[2]{};
    std::sscanf(serialized.c_str(), "%f,%f", &values[0], &values[1]);
    if (!ImGui::InputFloat2(label, values, "%.1f")) return false;
    char buffer[96];
    std::snprintf(buffer, sizeof(buffer), "%.3f,%.3f", values[0], values[1]);
    serialized = buffer;
    return true;
}

bool edit_vec3(const char* label, std::string& serialized) {
    float values[3]{};
    std::sscanf(serialized.c_str(), "%f,%f,%f", &values[0], &values[1], &values[2]);
    if (!ImGui::InputFloat3(label, values, "%.2f")) return false;
    char buffer[128];
    std::snprintf(buffer, sizeof(buffer), "%.3f,%.3f,%.3f", values[0], values[1], values[2]);
    serialized = buffer;
    return true;
}

bool edit_vec4(const char* label, std::string& serialized) {
    float values[4]{};
    std::sscanf(serialized.c_str(), "%f,%f,%f,%f", &values[0], &values[1], &values[2], &values[3]);
    if (!ImGui::InputFloat4(label, values, "%.2f")) return false;
    char buffer[160];
    std::snprintf(buffer, sizeof(buffer), "%.3f,%.3f,%.3f,%.3f", values[0], values[1], values[2], values[3]);
    serialized = buffer;
    return true;
}

SceneNode* scene_node_at(SceneDocument& scene, const std::vector<std::size_t>& path) {
    SceneNode* node = &scene.root;
    for (const auto index : path) {
        if (index >= node->children.size()) return nullptr;
        node = &node->children[index];
    }
    return node;
}

std::string scene_node_reference(const SceneDocument& scene,
                                 const std::vector<std::size_t>& path) {
    if (path.empty()) return ".";
    const SceneNode* node = &scene.root;
    std::string reference;
    for (const auto index : path) {
        if (index >= node->children.size()) return {};
        node = &node->children[index];
        if (!reference.empty()) reference.push_back('/');
        reference += node->name;
    }
    return reference;
}

struct SceneNodeChoice {
    std::string reference;
    std::string label;
};

void collect_scene_node_choices(const SceneNode& node, const std::string& parentReference,
                                std::vector<SceneNodeChoice>& choices) {
    const std::string reference = parentReference.empty() ? node.name :
        parentReference == "." ? node.name : parentReference + "/" + node.name;
    choices.push_back({parentReference.empty() ? "." : reference,
                       node.name + "  [" + node.type + "]"});
    for (const auto& child : node.children)
        collect_scene_node_choices(child, parentReference.empty() ? "." : reference, choices);
}

std::string default_connection_method(const std::string& nodeName,
                                      const std::string& signal) {
    std::string method = "on_";
    for (const unsigned char value : nodeName) {
        if (std::isalnum(value) || value == '_') method.push_back(static_cast<char>(value));
        else if (method.back() != '_') method.push_back('_');
    }
    if (method.back() != '_') method.push_back('_');
    method += signal;
    return method;
}

} // namespace

void draw_scene_inspector(SceneInspectorContext& context) {
    auto& showInspector = context.visible;
    auto& activeScene = context.scene;
    auto& selectedNodePath = context.selected_node_path;
    auto& markSceneChanged = context.mark_scene_changed;
    auto& status = context.status;
    auto& metadata = context.metadata;
    auto& selectedFile = context.selected_file;
    auto& projectRoot = context.project_root;
    auto& browseTarget = context.browse_target;
    auto& browseStoreProjectRelative = context.browse_store_project_relative;
    auto& folder = context.folder;
    auto& browse = context.browse;
    auto& browsePopupRequested = context.browse_popup_requested;
    auto& browsePopupOpen = context.browse_popup_open;
    auto& newConnectionSignal = context.new_connection_signal;
    auto& newConnectionTargetPath = context.new_connection_target_path;
    auto& showProjectSettings = context.show_project_settings;

        if (showInspector) {
                        if (ImGui::Begin("Node Inspector", &showInspector)) {
                            auto* node = scene_node_at(activeScene, selectedNodePath);
                            if (node) {
                                ImGui::TextUnformatted("Node Properties");
                                ImGui::BeginDisabled(selectedNodePath.empty());
                                auto moveSelectedNode = [&](SceneNodeMove operation) {
                                    const std::string oldReference = scene_node_reference(activeScene, selectedNodePath);
                                    if (!move_scene_node(activeScene, selectedNodePath, operation)) return false;
                                    markSceneChanged();
                                    return true;
                                };
                                if (ImGui::SmallButton("Up")) moveSelectedNode(SceneNodeMove::Up);
                                ImGui::SameLine();
                                if (ImGui::SmallButton("Down")) moveSelectedNode(SceneNodeMove::Down);
                                ImGui::SameLine();
                                if (ImGui::SmallButton("Indent")) moveSelectedNode(SceneNodeMove::IntoPreviousSibling);
                                ImGui::SameLine();
                                if (ImGui::SmallButton("Outdent")) moveSelectedNode(SceneNodeMove::OutToGrandparent);
                                ImGui::EndDisabled();
                                node = scene_node_at(activeScene, selectedNodePath);
                                const std::string oldNodeReference = scene_node_reference(activeScene, selectedNodePath);
                                if (edit("Name", node->name)) {
                                    rewrite_scene_node_path_prefix(activeScene, oldNodeReference,
                                        scene_node_reference(activeScene, selectedNodePath));
                                    markSceneChanged();
                                }
                                const bool rootNode = selectedNodePath.empty();
                                const char* rootTypes[] = {"Node", "Node2D", "Node3D", "Control"};
                const char* childTypes[] = {"Node", "Node2D", "Node3D", "Control", "Panel", "TabContainer", "ScrollBox", "TextureRect", "MeshInstance3D", "AudioStreamPlayer", "VideoStreamPlayer", "Label", "Button", "CheckBox", "LineEdit", "Camera3D", "DirectionalLight3D", "WiiUGamePadViewport"};
                                const char* preview = node->type.c_str();
                                if (ImGui::BeginCombo("Type", preview)) {
                                    const auto count = rootNode ? 4 : static_cast<int>(std::size(childTypes));
                                    for (int i = 0; i < count; ++i) {
                                        const char* type = rootNode ? rootTypes[i] : childTypes[i];
                                        if (ImGui::Selectable(type, node->type == type)) {
                                            node->type = type;
                                            markSceneChanged();
                                        }
                                    }
                                    ImGui::EndCombo();
                                }
                                auto editSceneProperty = [&](const char* label, const char* key) {
                                    std::string& value = node->properties[key];
                                    if (edit(label, value)) markSceneChanged();
                                };
                                auto editSceneFlag = [&](const char* label, const char* key) {
                                    const auto found = node->properties.find(key);
                                    const bool defaultValue = std::string(key) == "visible" ||
                                        std::string(key) == "enabled" ||
                                        std::string(key) == "editable" ||
                                        std::string(key) == "vertical_scrolling" ||
                                        std::string(key) == "show_scrollbar";
                                    bool value = found == node->properties.end()
                                        ? defaultValue : found->second == "true";
                                    if (ImGui::Checkbox(label, &value)) {
                                        node->properties[key] = value ? "true" : "false";
                                        markSceneChanged();
                                    }
                                };
                                editSceneFlag("Visible", "visible");
                                if (node->type == "Control" || node->type == "Panel" ||
                                    node->type == "TabContainer" || node->type == "ScrollBox" ||
                                    node->type == "TextureRect" || node->type == "Button" ||
                                    node->type == "CheckBox" || node->type == "LineEdit" ||
                                    node->type == "WiiUGamePadViewport")
                                    editSceneFlag("Enabled", "enabled");
                                auto editSceneFloat = [&](const char* label, const char* key, float fallback) {
                                    float value = fallback;
                                    const auto found = node->properties.find(key);
                                    if (found != node->properties.end())
                                        std::sscanf(found->second.c_str(), "%f", &value);
                                    if (ImGui::InputFloat(label, &value, 1.0f, 10.0f, "%.3f")) {
                                        char serialized[64];
                                        std::snprintf(serialized, sizeof(serialized), "%.6g", value);
                                        node->properties[key] = serialized;
                                        markSceneChanged();
                                    }
                                };
                                auto editSceneFloatRange = [&](const char* label, const char* key,
                                                               float fallback, float minimum,
                                                               float maximum) {
                                    float value = fallback;
                                    const auto found = node->properties.find(key);
                                    if (found != node->properties.end())
                                        std::sscanf(found->second.c_str(), "%f", &value);
                                    if (ImGui::InputFloat(label, &value, 0.1f, 1.0f, "%.3f")) {
                                        value = std::clamp(value, minimum, maximum);
                                        char serialized[64];
                                        std::snprintf(serialized, sizeof(serialized), "%.6g", value);
                                        node->properties[key] = serialized;
                                        markSceneChanged();
                                    }
                                };
                                auto editSceneBitfield = [&](const char* label, const char* key,
                                                             int fallback, int minimum) {
                                    int value = fallback;
                                    const auto found = node->properties.find(key);
                                    if (found != node->properties.end())
                                        std::sscanf(found->second.c_str(), "%d", &value);
                                    if (ImGui::InputInt(label, &value)) {
                                        value = std::clamp(value, minimum, 65535);
                                        char serialized[16];
                                        std::snprintf(serialized, sizeof(serialized), "%d", value);
                                        node->properties[key] = serialized;
                                        markSceneChanged();
                                    }
                                };
                                if (node->type == "Control" || node->type == "Panel" || node->type == "TabContainer" || node->type == "ScrollBox" || node->type == "TextureRect" || node->type == "Button" || node->type == "CheckBox" || node->type == "LineEdit" || node->type == "Label" || node->type == "WiiUGamePadViewport") {
                                    if (edit_vec2("Position (x, y)", node->properties["position"])) markSceneChanged();
                                    if (edit_vec2("Size (width, height)", node->properties["size"])) markSceneChanged();
                                    if (ImGui::TreeNode("Anchors and offsets")) {
                                        if (edit_vec4("Anchors (L,T,R,B)", node->properties["anchors"])) markSceneChanged();
                                        if (edit_vec4("Offsets (L,T,R,B)", node->properties["offsets"])) markSceneChanged();
                                        if (edit_vec2("Custom minimum size", node->properties["custom_minimum_size"])) markSceneChanged();
                                        ImGui::TextDisabled("Anchors are normalized to the parent control; offsets use pixels.");
                                        ImGui::TreePop();
                                    }
                                }
                                if (node->type == "TabContainer") {
                                    editSceneBitfield("Current tab", "current_tab", 0, 0);
                                    editSceneFloatRange("Tab bar height", "tab_bar_height", 28.0f, 0.0f, 256.0f);
                                    ImGui::TextDisabled("Each direct child is a page; click a tab in the viewport to switch pages.");
                                }
                                if (node->type == "ScrollBox") {
                                    editSceneFlag("Vertical scrolling", "vertical_scrolling");
                                    editSceneFlag("Horizontal scrolling", "horizontal_scrolling");
                                    editSceneFlag("Show scrollbars", "show_scrollbar");
                                    editSceneFloatRange("Wheel step", "wheel_step", 42.0f, 1.0f, 1000.0f);
                                    ImGui::TextDisabled("ScrollBox clips its children and creates scrollbars when content exceeds its viewport.");
                                }
                                if (node->type == "Node2D") {
                                    if (edit_vec2("Position", node->properties["position"])) markSceneChanged();
                                    if (edit_vec2("Scale", node->properties["scale"])) markSceneChanged();
                                    editSceneFloat("Rotation (radians)", "rotation", 0.0f);
                                    auto& shape = node->properties["physics2d_shape"];
                                    const char* shape_names[] = {"None", "Box"};
                                    const char* shape_values[] = {"", "box"};
                                    int shape_index = shape == "box" ? 1 : 0;
                                    if (ImGui::Combo("2D physics collider", &shape_index,
                                                     shape_names, 2)) {
                                        shape = shape_values[shape_index];
                                        if (shape_index != 0 && node->properties["physics2d_dimensions"].empty())
                                            node->properties["physics2d_dimensions"] = "0.5,0.5";
                                        if (shape_index != 0 && node->properties["physics2d_density"].empty())
                                            node->properties["physics2d_density"] = "1";
                                        markSceneChanged();
                                    }
                                    if (shape_index != 0) {
                                        auto& dimensions = node->properties["physics2d_dimensions"];
                                        if (dimensions.empty()) dimensions = "0.5,0.5";
                                        if (edit_vec2("Box half extents", dimensions)) markSceneChanged();
                                        editSceneFloatRange("Density", "physics2d_density", 1.0f,
                                            0.001f, 1000000.0f);
                                        if (node->properties["physics2d_dynamic"].empty())
                                            node->properties["physics2d_dynamic"] = "true";
                                        editSceneFlag("Dynamic body", "physics2d_dynamic");
                                        bool enabled = node->properties["physics2d_enabled"] != "false";
                                        if (ImGui::Checkbox("2D physics enabled", &enabled)) {
                                            node->properties["physics2d_enabled"] = enabled ? "true" : "false";
                                            markSceneChanged();
                                        }
                                        ImGui::TextDisabled("Box2D scene physics requires the optional Box2D Engine build; transforms must have unit scale.");
                                    }
                                }
                                if (node->type == "Node3D" || node->type == "MeshInstance3D" ||
                                    node->type == "Camera3D" || node->type == "DirectionalLight3D") {
                                    if (edit_vec3("Position", node->properties["position"])) markSceneChanged();
                                    if (edit_vec3("Scale", node->properties["scale"])) markSceneChanged();
                                    if (edit_vec4("Rotation quaternion (x,y,z,w)", node->properties["rotation_quaternion"])) markSceneChanged();
                                    ImGui::TextDisabled("Rotation is stored as a quaternion; the default is identity.");
                                }
                                if (node->type == "Node3D" || node->type == "MeshInstance3D") {
                                    auto& physicsShape = node->properties["physics_shape"];
                                    const char* physicsShapes[] = {"None", "Box", "Sphere", "Capsule"};
                                    const char* physicsValues[] = {"", "box", "sphere", "capsule"};
                                    int physicsShapeIndex = 0;
                                    for (int i = 1; i < 4; ++i)
                                        if (physicsShape == physicsValues[i]) physicsShapeIndex = i;
                                    if (ImGui::Combo("Physics collider", &physicsShapeIndex, physicsShapes, 4)) {
                                        physicsShape = physicsValues[physicsShapeIndex];
                                        if (physicsShapeIndex == 0) {
                                            for (const char* key : {"physics_joint_type",
                                                    "physics_joint_body", "physics_joint_pivot_a",
                                                    "physics_joint_pivot_b", "physics_joint_axis_a",
                                                    "physics_joint_axis_b", "physics_joint_enabled"})
                                                node->properties.erase(key);
                                        }
                                        if (physicsShapeIndex != 0 && node->properties["physics_dimensions"].empty())
                                            node->properties["physics_dimensions"] = "0.5,0.5,0.5";
                                        if (physicsShapeIndex != 0 && node->properties["physics_mass"].empty())
                                            node->properties["physics_mass"] = "1";
                                        if (physicsShapeIndex != 0 && node->properties["physics_friction"].empty())
                                            node->properties["physics_friction"] = "0.5";
                                        if (physicsShapeIndex != 0 && node->properties["physics_restitution"].empty())
                                            node->properties["physics_restitution"] = "0";
                                        if (physicsShapeIndex != 0 && node->properties["physics_collision_layer"].empty())
                                            node->properties["physics_collision_layer"] = "1";
                                        if (physicsShapeIndex != 0 && node->properties["physics_collision_mask"].empty())
                                            node->properties["physics_collision_mask"] = "65535";
                                        markSceneChanged();
                                    }
                                    if (physicsShapeIndex != 0) {
                                        auto& dimensions = node->properties["physics_dimensions"];
                                        if (dimensions.empty()) dimensions = "0.5,0.5,0.5";
                                        if (edit_vec3("Collider dimensions", dimensions)) markSceneChanged();
                                        editSceneFloatRange("Mass (0 = static)", "physics_mass",
                                            1.0f, 0.0f, 10000000.0f);
                                        editSceneFloatRange("Friction", "physics_friction",
                                            0.5f, 0.0f, 10000.0f);
                                        editSceneFloatRange("Restitution (0–1)",
                                            "physics_restitution", 0.0f, 0.0f, 1.0f);
                                        editSceneBitfield("Collision layer (bitfield)",
                                            "physics_collision_layer", 1, 1);
                                        editSceneBitfield("Collision mask (bitfield)",
                                            "physics_collision_mask", 65535, 0);
                                        bool physicsEnabled = node->properties["physics_enabled"] != "false";
                                        if (ImGui::Checkbox("Physics enabled", &physicsEnabled)) {
                                            node->properties["physics_enabled"] = physicsEnabled ? "true" : "false";
                                            markSceneChanged();
                                        }
                                        ImGui::TextDisabled("Box uses half extents; sphere uses X radius; capsule uses X radius and Y cylinder height. Collision uses Bullet's reciprocal group/mask filtering. Requires a Bullet-enabled runtime.");

                                        auto& jointType = node->properties["physics_joint_type"];
                                        const char* jointModes[] = {"None", "Hinge"};
                                        int jointMode = jointType == "hinge" ? 1 : 0;
                                        if (ImGui::Combo("3D joint", &jointMode, jointModes, 2)) {
                                            if (jointMode == 0) {
                                                for (const char* key : {"physics_joint_type",
                                                        "physics_joint_body", "physics_joint_pivot_a",
                                                        "physics_joint_pivot_b", "physics_joint_axis_a",
                                                        "physics_joint_axis_b", "physics_joint_enabled"})
                                                    node->properties.erase(key);
                                            } else {
                                                node->properties["physics_joint_type"] = "hinge";
                                                node->properties.try_emplace("physics_joint_pivot_a", "0,0,0");
                                                node->properties.try_emplace("physics_joint_pivot_b", "0,0,0");
                                                node->properties.try_emplace("physics_joint_axis_a", "0,0,1");
                                                node->properties.try_emplace("physics_joint_axis_b", "0,0,1");
                                                node->properties.try_emplace("physics_joint_enabled", "true");
                                            }
                                            markSceneChanged();
                                        }
                                        if (jointMode == 1) {
                                            std::vector<SceneNode*> bodyCandidates;
                                            auto collectBodies = [&](auto&& self, SceneNode& candidate) -> void {
                                                const bool spatial = candidate.type == "Node3D" ||
                                                    candidate.type == "MeshInstance3D" ||
                                                    candidate.type == "Camera3D" ||
                                                    candidate.type == "DirectionalLight3D";
                                                const auto shape = candidate.properties.find("physics_shape");
                                                if (&candidate != node && spatial && !candidate.id.empty() &&
                                                    shape != candidate.properties.end() && !shape->second.empty())
                                                    bodyCandidates.push_back(&candidate);
                                                for (auto& child : candidate.children) self(self, child);
                                            };
                                            collectBodies(collectBodies, activeScene.root);
                                            auto& targetId = node->properties["physics_joint_body"];
                                            std::string targetLabel = "Select a body";
                                            for (const auto* candidate : bodyCandidates)
                                                if (candidate->id == targetId)
                                                    targetLabel = candidate->name + " [" + candidate->id.substr(0, 8) + "]";
                                            if (ImGui::BeginCombo("Hinge body B", targetLabel.c_str())) {
                                                for (const auto* candidate : bodyCandidates) {
                                                    const std::string label = candidate->name + " [" + candidate->id.substr(0, 8) + "]";
                                                    if (ImGui::Selectable(label.c_str(), candidate->id == targetId)) {
                                                        targetId = candidate->id;
                                                        markSceneChanged();
                                                    }
                                                }
                                                ImGui::EndCombo();
                                            }
                                            if (edit_vec3("Pivot A (local)", node->properties["physics_joint_pivot_a"])) markSceneChanged();
                                            if (edit_vec3("Pivot B (local)", node->properties["physics_joint_pivot_b"])) markSceneChanged();
                                            if (edit_vec3("Axis A (local)", node->properties["physics_joint_axis_a"])) markSceneChanged();
                                            if (edit_vec3("Axis B (local)", node->properties["physics_joint_axis_b"])) markSceneChanged();
                                            editSceneFlag("Hinge enabled", "physics_joint_enabled");
                                            ImGui::TextDisabled("Body A is this node. Local pivots and axes are resolved by the optional Bullet scene driver.");
                                        }
                                    }
                                }
                                if (node->type == "Camera3D") {
                                    auto& projection = node->properties["projection"];
                                    if (projection.empty()) projection = "perspective";
                                    const char* projectionModes[] = {"perspective", "orthographic"};
                                    int projectionMode = projection == "orthographic" ? 1 : 0;
                                    if (ImGui::Combo("Projection", &projectionMode,
                                            projectionModes, 2)) {
                                        projection = projectionModes[projectionMode];
                                        markSceneChanged();
                                    }
                                    if (projectionMode == 0)
                                        editSceneFloat("Field of view (degrees)",
                                            "field_of_view_degrees", 75.0f);
                                    else
                                        editSceneFloat("Orthographic size", "orthographic_size", 10.0f);
                                    editSceneFloat("Near plane", "near_plane", 0.05f);
                                    editSceneFloat("Far plane", "far_plane", 4000.0f);
                                    ImGui::TextDisabled("Camera looks along local -Z. First visible Camera3D drives scene rendering.");
                                }
                                if (node->type == "DirectionalLight3D") {
                                    auto& color = node->properties["color"];
                                    if (color.empty()) color = "1,1,1,1";
                                    if (edit_vec4("Light color (r,g,b,a)", color)) markSceneChanged();
                                    editSceneFloat("Energy", "energy", 1.0f);
                                    ImGui::TextDisabled("Diffuse light points along local -Z; static glTF meshes use vertex normals and a small ambient floor.");
                                }
                                if (node->type == "WiiUGamePadViewport") {
                                    ImGui::TextDisabled("Wii U only: this subtree is omitted from non-Wii U exports.");
                                    ImGui::TextDisabled("Runtime DRC rendering and GamePad audio routing are not implemented yet.");
                                }
                                if (node->type == "TextureRect") {
                                    editSceneProperty("Texture resource", "texture");
                                    ImGui::SameLine();
                                    if (ImGui::Button("Choose image…")) {
                                        browseTarget = &node->properties["texture"];
                                        browseStoreProjectRelative = true;
                                        folder = false;
                                        const auto current = projectRoot / node->properties["texture"];
                                        browse = fs::is_directory(current.parent_path()) ? current.parent_path().string() : (projectRoot / "assets").string();
                                        browsePopupRequested = true;
                                        browsePopupOpen = true;
                                    }
                                    const char* aspectModes[] = {"Ignore aspect", "Keep aspect", "Keep aspect centered", "Keep aspect covered"};
                                    int aspectMode = 0;
                                    const auto& aspect = node->properties["aspect_mode"];
                                    if (aspect == "keep") aspectMode = 1;
                                    else if (aspect == "centered") aspectMode = 2;
                                    else if (aspect == "covered") aspectMode = 3;
                                    if (ImGui::Combo("Stretch mode", &aspectMode, aspectModes, 4)) {
                                        node->properties["aspect_mode"] = aspectMode == 1 ? "keep" : aspectMode == 2 ? "centered" : aspectMode == 3 ? "covered" : "ignore";
                                        markSceneChanged();
                                    }
                                    const char* filters[] = {"Linear", "Nearest"};
                                    int filter = node->properties["filter"] == "nearest" ? 1 : 0;
                                    if (ImGui::Combo("Texture filter", &filter, filters, 2)) {
                                        node->properties["filter"] = filter == 1 ? "nearest" : "linear";
                                        markSceneChanged();
                                    }
                                    ImGui::TextDisabled("Image resources are project-relative and loaded by the Engine image module.");
                                }
                                if (node->type == "MeshInstance3D") {
                                    editSceneProperty("Mesh resource", "mesh");
                                    ImGui::SameLine();
                                    if (ImGui::Button("Choose mesh…")) {
                                        browseTarget = &node->properties["mesh"];
                                        browseStoreProjectRelative = true;
                                        folder = false;
                                        const auto current = projectRoot / node->properties["mesh"];
                                        browse = fs::is_directory(current.parent_path()) ? current.parent_path().string() : (projectRoot / "assets").string();
                                        browsePopupRequested = true;
                                        browsePopupOpen = true;
                                    }
                                    ImGui::TextDisabled("Mesh resources accept supported glTF/GLB models.");
                                }
                                if (node->type == "AudioStreamPlayer") {
                                    editSceneProperty("Audio path", "stream");
                                    editSceneFlag("Autoplay", "autoplay");
                                    editSceneFlag("Looping", "looping");
                                    const char* outputLabels[] = {"Main output", "Controller speaker", "Wii Remote speaker", "Wii U GamePad speakers"};
                                    const char* outputValues[] = {"main", "controller", "wiimote", "wiiu_gamepad"};
                                    int output = 0;
                                    for (int i = 1; i < 4; ++i)
                                        if (node->properties["output_route"] == outputValues[i]) output = i;
                                    if (ImGui::Combo("Output route", &output, outputLabels, 4)) {
                                        node->properties["output_route"] = outputValues[output];
                                        markSceneChanged();
                                    }
                                    if (output == 1) editSceneProperty("Controller device ID", "output_device_id");
                                    if (output != 0) ImGui::TextDisabled("Route metadata only; no controller-speaker audio backend is available yet.");
                                }
                                if (node->type == "VideoStreamPlayer") {
                                    editSceneProperty("Video path", "stream");
                                    editSceneFlag("Autoplay", "autoplay");
                                }
                                if (node->type == "Button" || node->type == "CheckBox")
                                    editSceneProperty(node->type == "CheckBox" ? "CheckBox text" : "Button text", "text");
                                if (node->type == "CheckBox") editSceneFlag("Checked", "checked");
                                if (node->type == "LineEdit") {
                                    editSceneProperty("Initial text", "text");
                                    editSceneProperty("Placeholder", "placeholder");
                                    editSceneProperty("Maximum characters (0 = unlimited)", "max_length");
                                    editSceneFlag("Editable", "editable");
                                    ImGui::TextDisabled("Runtime text entry uses SDL text input; controller keyboards are platform-specific.");
                                }
                                if (node->type == "Label") {
                                    editSceneProperty("Text", "text");
                                    editSceneFlag("Wrap text", "autowrap");
                                }
                                if (node->type == "Button" || node->type == "CheckBox" || node->type == "LineEdit" || node->type == "TabContainer" || node->type == "ScrollBox") {
                                    if (ImGui::TreeNode("Signals")) {
                                        const std::string sourceReference =
                                            scene_node_reference(activeScene, selectedNodePath);
                                        std::vector<const char*> signalChoices;
                                        if (node->type == "Button") signalChoices = {"pressed"};
                                        else if (node->type == "CheckBox") signalChoices = {"pressed", "toggled"};
                                        else if (node->type == "LineEdit") signalChoices = {"text_changed", "text_submitted"};
                                        else if (node->type == "TabContainer") signalChoices = {"tab_changed"};
                                        else if (node->type == "ScrollBox") signalChoices = {"scrolled"};
                                        if (std::find_if(signalChoices.begin(), signalChoices.end(), [&](const char* choice) {
                                                return newConnectionSignal == choice;
                                            }) == signalChoices.end())
                                            newConnectionSignal = signalChoices.front();
                                        if (signalChoices.size() == 1) {
                                            ImGui::Text("Signal: %s", signalChoices.front());
                                        } else if (ImGui::BeginCombo("Signal", newConnectionSignal.c_str())) {
                                            for (const char* choice : signalChoices) {
                                                if (ImGui::Selectable(choice, newConnectionSignal == choice))
                                                    newConnectionSignal = choice;
                                            }
                                            ImGui::EndCombo();
                                        }

                                        std::vector<SceneNodeChoice> choices;
                                        collect_scene_node_choices(activeScene.root, "", choices);
                                        const auto selectedTarget = std::find_if(choices.begin(), choices.end(),
                                            [&](const SceneNodeChoice& choice) {
                                                return choice.reference == newConnectionTargetPath;
                                            });
                                        if (selectedTarget == choices.end()) newConnectionTargetPath = ".";
                                        const auto targetChoice = std::find_if(choices.begin(), choices.end(),
                                            [&](const SceneNodeChoice& choice) {
                                                return choice.reference == newConnectionTargetPath;
                                            });
                                        const std::string targetLabel = targetChoice == choices.end()
                                            ? "Choose target node" : targetChoice->label + "  (" + targetChoice->reference + ")";
                                        if (ImGui::BeginCombo("Target node", targetLabel.c_str())) {
                                            for (const auto& choice : choices) {
                                                const std::string label = choice.label + "  (" + choice.reference + ")";
                                                if (ImGui::Selectable(label.c_str(),
                                                        choice.reference == newConnectionTargetPath))
                                                    newConnectionTargetPath = choice.reference;
                                            }
                                            ImGui::EndCombo();
                                        }
                                        const std::string defaultMethod = default_connection_method(
                                            node->name, newConnectionSignal);
                                        if (ImGui::Button("Connect signal", ImVec2(-1, 0))) {
                                            const auto duplicate = std::find_if(activeScene.connections.begin(),
                                                activeScene.connections.end(), [&](const SceneSignalConnection& item) {
                                                    return item.source_path == sourceReference &&
                                                        item.signal == newConnectionSignal &&
                                                        item.target_path == newConnectionTargetPath &&
                                                        item.method == defaultMethod;
                                                });
                                            if (duplicate != activeScene.connections.end()) {
                                                status = "That signal connection already exists";
                                            } else {
                                                activeScene.connections.push_back({sourceReference,
                                                    newConnectionSignal, newConnectionTargetPath, defaultMethod});
                                                markSceneChanged();
                                            }
                                        }
                                        ImGui::TextDisabled("Connections call an explicitly bound C++ method at runtime.");

                                        bool removeConnection = false;
                                        std::size_t connectionIndex = 0;
                                        for (auto& connection : activeScene.connections) {
                                            if (connection.source_path == sourceReference) {
                                                ImGui::PushID(static_cast<int>(connectionIndex));
                                                ImGui::Separator();
                                                ImGui::Text("%s → %s", connection.signal.c_str(),
                                                    connection.target_path.c_str());
                                                std::string previousMethod = connection.method;
                                                if (edit("Method", connection.method)) {
                                                    bool valid = !connection.method.empty();
                                                    for (std::size_t i = 0; valid && i < connection.method.size(); ++i) {
                                                        const auto value = static_cast<unsigned char>(connection.method[i]);
                                                        valid = std::isalpha(value) || value == '_' ||
                                                            (i > 0 && std::isdigit(value));
                                                    }
                                                    if (!valid) {
                                                        connection.method = std::move(previousMethod);
                                                        status = "Method must be a valid C++ identifier";
                                                    } else {
                                                        markSceneChanged();
                                                    }
                                                }
                                                if (ImGui::SmallButton("Remove connection")) removeConnection = true;
                                                ImGui::PopID();
                                                if (removeConnection) break;
                                            }
                                            ++connectionIndex;
                                        }
                                        if (removeConnection && connectionIndex < activeScene.connections.size()) {
                                            activeScene.connections.erase(activeScene.connections.begin() +
                                                static_cast<std::ptrdiff_t>(connectionIndex));
                                            markSceneChanged();
                                        }
                                        ImGui::TreePop();
                                    }
                                }
                                if (ImGui::Button("Remove Node", ImVec2(-1, 0))) {
                                    if (selectedNodePath.empty()) status = "The scene root cannot be removed";
                                    else {
                                        const std::string removedReference =
                                            scene_node_reference(activeScene, selectedNodePath);
                                        auto parentPath = selectedNodePath;
                                        const auto childIndex = parentPath.back();
                                        parentPath.pop_back();
                                        if (auto* parent = scene_node_at(activeScene, parentPath); parent && childIndex < parent->children.size()) {
                                            parent->children.erase(parent->children.begin() + static_cast<std::ptrdiff_t>(childIndex));
                                            const auto underRemoved = [&](const std::string& reference) {
                                                return reference == removedReference ||
                                                    (reference.size() > removedReference.size() &&
                                                     reference.compare(0, removedReference.size(), removedReference) == 0 &&
                                                     reference[removedReference.size()] == '/');
                                            };
                                            activeScene.connections.erase(std::remove_if(
                                                activeScene.connections.begin(), activeScene.connections.end(),
                                                [&](const SceneSignalConnection& connection) {
                                                    return underRemoved(connection.source_path) ||
                                                        underRemoved(connection.target_path);
                                                }), activeScene.connections.end());
                                            selectedNodePath = std::move(parentPath);
                                            markSceneChanged();
                                        }
                                    }
                                }
                            } else {
                                ImGui::TextDisabled("No scene node selected");
                            }
                            ImGui::Separator();
                            ImGui::TextWrapped("Project: %s", metadata.title.c_str());
                            if (!selectedFile.empty()) ImGui::TextWrapped("Selected: %s", selectedFile.c_str());
                            if (ImGui::Button("Project Settings…")) showProjectSettings = true;
                        }
                        ImGui::End();
                    }
}

} // namespace proteus::gui
