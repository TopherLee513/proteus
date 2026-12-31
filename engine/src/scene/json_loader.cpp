#include <proteus/scene_json.hpp>
#if defined(PROTEUS_SCENE_JSON_HAS_PHYSICS3D)
#include <proteus/scene_physics3d.hpp>
#endif
#if defined(PROTEUS_SCENE_JSON_HAS_PHYSICS2D)
#include <proteus/scene_physics2d.hpp>
#endif

#include <json/json.h>

#include <cmath>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <limits>
#include <locale>
#include <sstream>
#include <set>
#include <utility>
#include <vector>

namespace proteus {
namespace {

constexpr std::size_t max_scene_bytes = 16u * 1024u * 1024u;
constexpr std::size_t max_scene_depth = 128;
constexpr std::size_t max_scene_nodes = 10000;

bool set_error(std::string& error, std::string message) {
    error = std::move(message);
    return false;
}

bool valid_property_name(const std::string& name) {
    if (name.empty()) return false;
    const auto first = static_cast<unsigned char>(name.front());
    if (!((first >= 'A' && first <= 'Z') || (first >= 'a' && first <= 'z') || first == '_'))
        return false;
    for (const unsigned char value : name)
        if (!((value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z') ||
              (value >= '0' && value <= '9') || value == '_')) return false;
    return true;
}

bool valid_method_name(const std::string& name) {
    if (name.empty()) return false;
    for (std::size_t i = 0; i < name.size(); ++i) {
        const auto value = static_cast<unsigned char>(name[i]);
        if (!((value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z') ||
              value == '_' || (i > 0 && value >= '0' && value <= '9'))) return false;
    }
    return true;
}

bool supported_signal(const Node& source, const std::string& signal) {
    if (node_cast<CheckBox>(&source)) return signal == "pressed" || signal == "toggled";
    if (node_cast<Button>(&source)) return signal == "pressed";
    if (node_cast<LineEdit>(&source))
        return signal == "text_changed" || signal == "text_submitted";
    if (node_cast<TabContainer>(&source)) return signal == "tab_changed";
    if (node_cast<ScrollBox>(&source)) return signal == "scrolled";
    if (node_cast<ItemList>(&source)) return signal == "item_selected";
    return false;
}

bool valid_editor_id(const std::string& id) {
    if (id.size() != 36) return false;
    for (std::size_t i = 0; i < id.size(); ++i) {
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (id[i] != '-') return false;
        } else {
            const auto value = static_cast<unsigned char>(id[i]);
            if (!((value >= '0' && value <= '9') || (value >= 'a' && value <= 'f') ||
                  (value >= 'A' && value <= 'F'))) return false;
        }
    }
    return true;
}

bool parse_components(const std::string& text, float* result, std::size_t count,
                      const std::string& field, const std::string& node_name,
                      std::string& error) {
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    for (std::size_t i = 0; i < count; ++i) {
        input >> std::ws;
        if (!(input >> result[i]) || !std::isfinite(result[i]))
            return set_error(error, "Node '" + node_name + "' has an invalid '" + field + "' vector");
        input >> std::ws;
        if (i + 1 < count) {
            char separator = 0;
            if (!(input >> separator) || separator != ',')
                return set_error(error, "Node '" + node_name + "' has an invalid '" + field + "' vector");
        }
    }
    input >> std::ws;
    if (!input.eof())
        return set_error(error, "Node '" + node_name + "' has extra values in '" + field + "'");
    return true;
}

bool property_bool(const std::map<std::string, std::string>& properties,
                   const char* key, bool fallback, const std::string& node_name,
                   bool& result, std::string& error) {
    const auto found = properties.find(key);
    if (found == properties.end() || found->second.empty()) {
        result = fallback;
        return true;
    }
    if (found->second == "true") {
        result = true;
        return true;
    }
    if (found->second == "false") {
        result = false;
        return true;
    }
    return set_error(error, "Node '" + node_name + "' property '" + key + "' must be true or false");
}

const std::string* property(const std::map<std::string, std::string>& properties, const char* key) {
    const auto found = properties.find(key);
    if (found == properties.end() || found->second.empty()) return nullptr;
    return &found->second;
}

bool property_bitfield(const std::map<std::string, std::string>& properties,
                       const char* key, uint16_t fallback,
                       bool allow_zero, const std::string& node_name,
                       uint16_t& result, std::string& error) {
    const auto* text = property(properties, key);
    if (!text) {
        result = fallback;
        return true;
    }
    float value[1]{};
    if (!parse_components(*text, value, 1, key, node_name, error)) return false;
    if (value[0] < (allow_zero ? 0.0f : 1.0f) || value[0] > 65535.0f ||
        std::floor(value[0]) != value[0])
        return set_error(error, "Node '" + node_name + "' property '" + key +
                                "' must be a valid 16-bit bitfield");
    result = static_cast<uint16_t>(value[0]);
    return true;
}

bool resolve_resource(const std::string& resource_root, const std::string& relative,
                      const std::string& node_name, const char* property_name,
                      std::string& result, std::string& error) {
    if (relative.empty()) {
        result.clear();
        return true;
    }
    if (relative.front() == '/' || relative.front() == '\\' ||
        (relative.size() > 1 && relative[1] == ':'))
        return set_error(error, "Node '" + node_name + "' property '" + property_name +
                                "' must be a project-relative path");

    std::vector<std::string> segments;
    std::string segment;
    auto accept_segment = [&]() -> bool {
        if (segment == "..")
            return set_error(error, "Node '" + node_name + "' property '" + property_name +
                                    "' cannot escape the project resource root");
        if (!segment.empty() && segment != ".") segments.push_back(segment);
        segment.clear();
        return true;
    };
    for (const char value : relative) {
        if (value == '/' || value == '\\') {
            if (!accept_segment()) return false;
        }
        else segment.push_back(value);
    }
    if (!accept_segment()) return false;
    if (segments.empty()) {
        result.clear();
        return true;
    }

    std::string path = resource_root;
    if (!path.empty() && path.back() != '/' && path.back() != '\\')
        path.push_back(path.find('\\') != std::string::npos && path.find('/') == std::string::npos ? '\\' : '/');
    for (std::size_t i = 0; i < segments.size(); ++i) {
        if (i) path.push_back(path.find('\\') != std::string::npos && path.find('/') == std::string::npos ? '\\' : '/');
        path += segments[i];
    }
    result = std::move(path);
    return true;
}

std::unique_ptr<Node> make_node(const std::string& type, const std::string& name,
                                std::string& error) {
    if (type == "Node") return std::make_unique<Node>(name);
    if (type == "Node2D") return std::make_unique<Node2D>(name);
    if (type == "Node3D") return std::make_unique<Node3D>(name);
    if (type == "MeshInstance3D") return std::make_unique<MeshInstance3D>(name);
    if (type == "Camera3D") return std::make_unique<Camera3D>(name);
    if (type == "DirectionalLight3D") return std::make_unique<DirectionalLight3D>(name);
    if (type == "Control") return std::make_unique<Control>(name);
    if (type == "Panel") return std::make_unique<Panel>(name);
    if (type == "ColorRect") return std::make_unique<ColorRect>(name);
    if (type == "HBoxContainer") return std::make_unique<HBoxContainer>(name);
    if (type == "VBoxContainer") return std::make_unique<VBoxContainer>(name);
    if (type == "TabContainer") return std::make_unique<TabContainer>(name);
    if (type == "ScrollBox") return std::make_unique<ScrollBox>(name);
    if (type == "ItemList") return std::make_unique<ItemList>(name);
    if (type == "WiiUGamePadViewport") return std::make_unique<WiiUGamePadViewport>(name);
    if (type == "TextureRect") return std::make_unique<TextureRect>(name);
    if (type == "CheckBox") return std::make_unique<CheckBox>(name);
    if (type == "Button") return std::make_unique<Button>(name);
    if (type == "Label") return std::make_unique<Label>(name);
    if (type == "LineEdit") return std::make_unique<LineEdit>(name);
    if (type == "AudioStreamPlayer") return std::make_unique<AudioStreamPlayer>(name);
    if (type == "VideoStreamPlayer") return std::make_unique<VideoStreamPlayer>(name);
    set_error(error, "Scene node type '" + type + "' has no runtime implementation");
    return {};
}

template<std::size_t N>
bool load_vector(const std::map<std::string, std::string>& properties, const char* key,
                 float (&values)[N], const std::string& node_name, std::string& error) {
    if (const auto* text = property(properties, key))
        return parse_components(*text, values, N, key, node_name, error);
    return true;
}

std::unique_ptr<Node> node_from_json(const Json::Value& value, std::size_t depth,
                                     std::size_t& count, const std::string& resource_root,
                                     std::set<std::string>& editor_ids, std::string& error) {
    if (depth > max_scene_depth) { set_error(error, "Scene node nesting exceeds 128 levels"); return {}; }
    if (++count > max_scene_nodes) { set_error(error, "Scene exceeds the 10000-node document limit"); return {}; }
    if (!value.isObject() || !value["type"].isString() || !value["name"].isString()) {
        set_error(error, "Scene node requires string 'type' and 'name' fields"); return {};
    }
    const std::string type = value["type"].asString();
    const std::string name = value["name"].asString();
    if (name.empty() || name.size() > 255) { set_error(error, "Scene node names must contain 1 to 255 characters"); return {}; }
    if (value.isMember("children") && !value["children"].isArray()) { set_error(error, "Scene node children must be an array"); return {}; }

    auto node = make_node(type, name, error);
    if (!node) return {};
    if (value.isMember("id")) {
        if (!value["id"].isString() || !valid_editor_id(value["id"].asString())) {
            set_error(error, "Scene node 'id' must be a canonical UUID"); return {};
        }
        node->editor_id = value["id"].asString();
        if (!editor_ids.insert(node->editor_id).second) { set_error(error, "Scene node IDs must be unique within a document"); return {}; }
    }
    for (const auto& key : value.getMemberNames()) {
        if (key == "type" || key == "name" || key == "id" || key == "children") continue;
        if (!valid_property_name(key)) { set_error(error, "Invalid scene property name: " + key); return {}; }
        if (!value[key].isString()) { set_error(error, "Scene node property '" + key + "' must be a string in schema version 1"); return {}; }
        node->properties.emplace(key, value[key].asString());
    }

    if (!property_bool(node->properties, "visible", true, name, node->visible, error)) return {};
    if (auto* node2d = node_cast<Node2D>(node.get())) {
        float position[2]{}; float scale[2]{1, 1};
        if (!load_vector(node->properties, "position", position, name, error) ||
            !load_vector(node->properties, "scale", scale, name, error)) return {};
        node2d->position = {position[0], position[1]}; node2d->scale = {scale[0], scale[1]};
        if (const auto* rotation = property(node->properties, "rotation")) {
            float parsed[1]{}; if (!parse_components(*rotation, parsed, 1, "rotation", name, error)) return {};
            node2d->rotation = parsed[0];
        }
#if defined(PROTEUS_SCENE_JSON_HAS_PHYSICS2D)
        if (const auto* shape = property(node->properties, "physics2d_shape")) {
            if (*shape != "box") { set_error(error, "Node '" + name + "' has an unknown physics2d_shape: " + *shape); return {}; }
            float dimensions[2]{0.5f, 0.5f};
            if (const auto* v = property(node->properties, "physics2d_dimensions")) if (!parse_components(*v, dimensions, 2, "physics2d_dimensions", name, error)) return {};
            float density[1]{1.0f};
            if (const auto* v = property(node->properties, "physics2d_density")) if (!parse_components(*v, density, 1, "physics2d_density", name, error)) return {};
            if (dimensions[0] <= 0 || dimensions[1] <= 0 || density[0] <= 0) { set_error(error, "Node '" + name + "' has invalid physics2d box dimensions or density"); return {}; }
            bool dynamic_body = true; if (!property_bool(node->properties, "physics2d_dynamic", true, name, dynamic_body, error)) return {};
            auto& body = node2d->add_component<physics::PhysicsBody2DComponent>(Vector2{dimensions[0], dimensions[1]}, dynamic_body, density[0]);
            if (!property_bool(node->properties, "physics2d_enabled", true, name, body.enabled, error)) return {};
        }
#endif
    }
    if (auto* node3d = node_cast<Node3D>(node.get())) {
        float position[3]{}; float scale[3]{1, 1, 1}; float rotation[4]{0, 0, 0, 1};
        if (!load_vector(node->properties, "position", position, name, error) ||
            !load_vector(node->properties, "scale", scale, name, error) ||
            !load_vector(node->properties, "rotation_quaternion", rotation, name, error)) return {};
        node3d->transform = transform_from_trs({position[0], position[1], position[2]}, {rotation[0], rotation[1], rotation[2], rotation[3]}, {scale[0], scale[1], scale[2]});
#if defined(PROTEUS_SCENE_JSON_HAS_PHYSICS3D)
        if (const auto* shape = property(node->properties, "physics_shape")) {
            physics::PhysicsBody3DComponent::Shape collider_shape;
            if (*shape == "box") collider_shape = physics::PhysicsBody3DComponent::Shape::Box;
            else if (*shape == "sphere") collider_shape = physics::PhysicsBody3DComponent::Shape::Sphere;
            else if (*shape == "capsule") collider_shape = physics::PhysicsBody3DComponent::Shape::Capsule;
            else { set_error(error, "Node '" + name + "' has an unknown physics_shape: " + *shape); return {}; }
            float dimensions[3]{0.5f, 0.5f, 0.5f}; if (!load_vector(node->properties, "physics_dimensions", dimensions, name, error)) return {};
            float mass[1]{1.0f}; if (const auto* v = property(node->properties, "physics_mass")) if (!parse_components(*v, mass, 1, "physics_mass", name, error)) return {};
            float friction[1]{0.5f}; if (const auto* v = property(node->properties, "physics_friction")) if (!parse_components(*v, friction, 1, "physics_friction", name, error)) return {};
            float restitution[1]{}; if (const auto* v = property(node->properties, "physics_restitution")) if (!parse_components(*v, restitution, 1, "physics_restitution", name, error)) return {};
            if (friction[0] < 0 || restitution[0] < 0 || restitution[0] > 1) { set_error(error, "Node '" + name + "' has invalid physics material values"); return {}; }
            uint16_t layer = 1, mask = 0xffff;
            if (!property_bitfield(node->properties, "physics_collision_layer", 1, false, name, layer, error) || !property_bitfield(node->properties, "physics_collision_mask", 0xffff, true, name, mask, error)) return {};
            auto& body = node3d->add_component<physics::PhysicsBody3DComponent>(collider_shape, Vector3{dimensions[0], dimensions[1], dimensions[2]}, mass[0], friction[0], restitution[0], layer, mask);
            if (!property_bool(node->properties, "physics_enabled", true, name, body.enabled, error)) return {};
        }
        if (const auto* joint_type = property(node->properties, "physics_joint_type")) {
            if (*joint_type != "hinge") { set_error(error, "Node '" + name + "' has an unknown physics_joint_type: " + *joint_type); return {}; }
            const auto* body_b = property(node->properties, "physics_joint_body");
            if (!body_b || !valid_editor_id(*body_b) || node3d->editor_id.empty()) { set_error(error, "Node '" + name + "' hinge requires a body UUID reference and its own scene UUID"); return {}; }
            if (!node3d->get_component<physics::PhysicsBody3DComponent>()) { set_error(error, "Node '" + name + "' hinge owner must also define physics_shape"); return {}; }
            float pa[3]{}, pb[3]{}, aa[3]{0, 0, 1}, ab[3]{0, 0, 1};
            if (!load_vector(node->properties, "physics_joint_pivot_a", pa, name, error) || !load_vector(node->properties, "physics_joint_pivot_b", pb, name, error) || !load_vector(node->properties, "physics_joint_axis_a", aa, name, error) || !load_vector(node->properties, "physics_joint_axis_b", ab, name, error)) return {};
            const auto nonzero = [](const float (&axis)[3]) { return axis[0] != 0 || axis[1] != 0 || axis[2] != 0; };
            if (!nonzero(aa) || !nonzero(ab)) { set_error(error, "Node '" + name + "' hinge axes must be nonzero"); return {}; }
            auto& joint = node3d->add_component<physics::PhysicsHingeJoint3DComponent>(*body_b, Vector3{pa[0], pa[1], pa[2]}, Vector3{pb[0], pb[1], pb[2]}, Vector3{aa[0], aa[1], aa[2]}, Vector3{ab[0], ab[1], ab[2]});
            if (!property_bool(node->properties, "physics_joint_enabled", true, name, joint.enabled, error)) return {};
        }
#endif
    }
    if (auto* camera = node_cast<Camera3D>(node.get())) {
        if (const auto* p = property(node->properties, "projection")) {
            if (*p == "perspective") camera->projection = Camera3DProjection::Perspective;
            else if (*p == "orthographic") camera->projection = Camera3DProjection::Orthographic;
            else { set_error(error, "Camera3D node '" + name + "' has an unknown projection mode: " + *p); return {}; }
        }
        const struct { const char* key; float* value; } fields[] = {{"field_of_view_degrees", &camera->field_of_view_degrees}, {"orthographic_size", &camera->orthographic_size}, {"near_plane", &camera->near_plane}, {"far_plane", &camera->far_plane}};
        for (const auto& field : fields) if (const auto* v = property(node->properties, field.key)) if (!parse_components(*v, field.value, 1, field.key, name, error)) return {};
        if ((camera->projection == Camera3DProjection::Perspective && (camera->field_of_view_degrees <= 0 || camera->field_of_view_degrees >= 180)) || (camera->projection == Camera3DProjection::Orthographic && camera->orthographic_size <= 0) || camera->near_plane <= 0 || camera->far_plane <= camera->near_plane) { set_error(error, "Camera3D node '" + name + "' has invalid projection values"); return {}; }
    }
    if (auto* light = node_cast<DirectionalLight3D>(node.get())) {
        if (const auto* v = property(node->properties, "color")) { float color[4]{1, 1, 1, 1}; if (!parse_components(*v, color, 4, "color", name, error)) return {}; light->color = {color[0], color[1], color[2], color[3]}; }
        if (const auto* v = property(node->properties, "energy")) { float energy[1]{}; if (!parse_components(*v, energy, 1, "energy", name, error)) return {}; light->energy = energy[0]; }
        if (light->energy < 0) { set_error(error, "DirectionalLight3D node '" + name + "' has negative energy"); return {}; }
    }
    if (auto* mesh = node_cast<MeshInstance3D>(node.get())) if (const auto* p = property(node->properties, "mesh")) if (!resolve_resource(resource_root, *p, name, "mesh", mesh->mesh_path, error)) return {};
    if (auto* ui = node_cast<NodeUI>(node.get())) {
        float position[2]{}, size[2]{}, anchors[4]{}, offsets[4]{}, minimum[2]{};
        if (!load_vector(node->properties, "position", position, name, error) || !load_vector(node->properties, "size", size, name, error) || !load_vector(node->properties, "anchors", anchors, name, error) || !load_vector(node->properties, "offsets", offsets, name, error) || !load_vector(node->properties, "custom_minimum_size", minimum, name, error)) return {};
        ui->position = {position[0], position[1]}; ui->size = {size[0], size[1]}; ui->anchors = {anchors[0], anchors[1], anchors[2], anchors[3]}; ui->offsets = {offsets[0], offsets[1], offsets[2], offsets[3]}; ui->custom_minimum_size = {minimum[0], minimum[1]};
        if (!property_bool(node->properties, "enabled", true, name, ui->enabled, error) ||
            !property_bool(node->properties, "expand_horizontal", false, name, ui->expand_horizontal, error) ||
            !property_bool(node->properties, "expand_vertical", false, name, ui->expand_vertical, error)) return {};
        bool theme_override = false;
        if (!property_bool(node->properties, "theme_override", false, name, theme_override, error)) return {};
        if (theme_override) {
            auto theme = std::make_shared<Theme>();
            const struct { const char* key; Color* color; } colors[] = {
                {"theme_panel_background", &theme->panel_background},
                {"theme_panel_border", &theme->panel_border},
                {"theme_button_normal", &theme->button_normal},
                {"theme_button_hover", &theme->button_hover},
                {"theme_text", &theme->text}, {"theme_focus", &theme->focus}
            };
            for (const auto& field : colors) {
                if (const auto* value = property(node->properties, field.key)) {
                    float color[4]{};
                    if (!parse_components(*value, color, 4, field.key, name, error)) return {};
                    for (const float channel : color)
                        if (channel < 0.0f || channel > 1.0f) {
                            set_error(error, "Node '" + name + "' theme colors must be in the range 0 to 1");
                            return {};
                        }
                    *field.color = {color[0], color[1], color[2], color[3]};
                }
            }
            const struct { const char* key; real_t* value; } metrics[] = {
                {"theme_border_width", &theme->border_width},
                {"theme_padding", &theme->padding},
                {"theme_button_padding", &theme->button_padding}
            };
            for (const auto& field : metrics) {
                float value[1]{*field.value};
                if (load_vector(node->properties, field.key, value, name, error)) {
                    if (value[0] < 0.0f || value[0] > 256.0f) {
                        set_error(error, "Node '" + name + "' theme spacing must be in the range 0 to 256");
                        return {};
                    }
                    *field.value = value[0];
                } else return {};
            }
            ui->theme = std::move(theme);
        }
    }
    if (auto* panel = node_cast<Panel>(node.get())) {
        if (const auto* value = property(node->properties, "background_color")) {
            float color[4]{};
            if (!parse_components(*value, color, 4, "background_color", name, error)) return {};
            panel->background_color = {color[0], color[1], color[2], color[3]};
        }
        if (const auto* value = property(node->properties, "border_color")) {
            float color[4]{};
            if (!parse_components(*value, color, 4, "border_color", name, error)) return {};
            panel->border_color = {color[0], color[1], color[2], color[3]};
        }
        float border_width[1]{panel->border_width};
        if (!load_vector(node->properties, "border_width", border_width, name, error) ||
            border_width[0] < 0) {
            set_error(error, "Node '" + name + "' has an invalid panel border_width");
            return {};
        }
        panel->border_width = border_width[0];
    }
    if (auto* color_rect = node_cast<ColorRect>(node.get())) {
        if (const auto* value = property(node->properties, "color")) {
            float color[4]{};
            if (!parse_components(*value, color, 4, "color", name, error)) return {};
            for (const auto channel : color) {
                if (channel < 0.0f || channel > 1.0f) {
                    set_error(error, "Node '" + name + "' color channels must be from 0 to 1");
                    return {};
                }
            }
            color_rect->color = {color[0], color[1], color[2], color[3]};
        }
    }
    if (auto* container = node_cast<BoxContainer>(node.get())) {
        float separation[1]{container->separation};
        float padding[1]{container->padding};
        if (!load_vector(node->properties, "separation", separation, name, error) ||
            !load_vector(node->properties, "padding", padding, name, error) ||
            !property_bool(node->properties, "fill_cross_axis", true, name,
                           container->fill_cross_axis, error)) return {};
        if (separation[0] < 0 || separation[0] > 256 || padding[0] < 0 || padding[0] > 256) {
            set_error(error, "Node '" + name + "' has invalid box layout spacing or padding");
            return {};
        }
        container->separation = separation[0];
        container->padding = padding[0];
        if (const auto* alignment = property(node->properties, "main_alignment")) {
            if (*alignment == "begin") container->main_alignment = BoxMainAlignment::Begin;
            else if (*alignment == "center") container->main_alignment = BoxMainAlignment::Center;
            else if (*alignment == "end") container->main_alignment = BoxMainAlignment::End;
            else if (*alignment == "space_between") container->main_alignment = BoxMainAlignment::SpaceBetween;
            else { set_error(error, "Node '" + name + "' has an invalid main_alignment"); return {}; }
        }
        if (const auto* alignment = property(node->properties, "cross_alignment")) {
            if (*alignment == "fill") container->cross_alignment = BoxCrossAlignment::Fill;
            else if (*alignment == "begin") container->cross_alignment = BoxCrossAlignment::Begin;
            else if (*alignment == "center") container->cross_alignment = BoxCrossAlignment::Center;
            else if (*alignment == "end") container->cross_alignment = BoxCrossAlignment::End;
            else { set_error(error, "Node '" + name + "' has an invalid cross_alignment"); return {}; }
            container->fill_cross_axis = container->cross_alignment == BoxCrossAlignment::Fill;
        } else if (!container->fill_cross_axis) {
            container->cross_alignment = BoxCrossAlignment::Begin;
        }
    }
    if (auto* tabs = node_cast<TabContainer>(node.get())) {
        float current[1]{}, bar_height[1]{tabs->tab_bar_height};
        if (!load_vector(node->properties, "current_tab", current, name, error) ||
            !load_vector(node->properties, "tab_bar_height", bar_height, name, error)) return {};
        if (current[0] < 0 || std::floor(current[0]) != current[0] ||
            static_cast<double>(current[0]) > static_cast<double>(std::numeric_limits<std::size_t>::max()) ||
            bar_height[0] < 0) {
            set_error(error, "Node '" + name + "' has invalid tab settings");
            return {};
        }
        tabs->current_tab = static_cast<std::size_t>(current[0]);
        tabs->tab_bar_height = bar_height[0];
    }
    if (auto* scroll = node_cast<ScrollBox>(node.get())) {
        float offset[2]{};
        if (!property_bool(node->properties, "vertical_scrolling", true, name,
                           scroll->vertical_scrolling, error) ||
            !property_bool(node->properties, "horizontal_scrolling", false, name,
                           scroll->horizontal_scrolling, error) ||
            !property_bool(node->properties, "show_scrollbar", true, name,
                           scroll->show_scrollbar, error) ||
            !load_vector(node->properties, "scroll_offset", offset, name, error)) return {};
        scroll->scroll_offset = {offset[0], offset[1]};
        float wheel_step[1]{scroll->wheel_step};
        if (!load_vector(node->properties, "wheel_step", wheel_step, name, error) ||
            wheel_step[0] <= 0) {
            set_error(error, "Node '" + name + "' has an invalid scroll wheel step");
            return {};
        }
        scroll->wheel_step = wheel_step[0];
    }
    if (auto* list = node_cast<ItemList>(node.get())) {
        if (const auto* items = property(node->properties, "items"); items && !items->empty()) {
            std::size_t start = 0;
            while (start <= items->size()) {
                const auto end = items->find('\n', start);
                list->items.push_back(items->substr(start,
                    end == std::string::npos ? std::string::npos : end - start));
                if (end == std::string::npos) break;
                start = end + 1;
            }
        }
        float selected[1]{-1}, row_height[1]{list->row_height};
        if (!load_vector(node->properties, "selected", selected, name, error) ||
            !load_vector(node->properties, "row_height", row_height, name, error)) return {};
        if (list->items.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
            selected[0] < -1 || std::floor(selected[0]) != selected[0] ||
            selected[0] >= static_cast<float>(list->items.size()) || row_height[0] <= 0) {
            set_error(error, "Node '" + name + "' has invalid ItemList selection or row_height");
            return {};
        }
        list->selected = static_cast<int>(selected[0]);
        list->row_height = row_height[0];
    }
    if (auto* texture = node_cast<TextureRect>(node.get())) {
        if (const auto* p = property(node->properties, "texture")) if (!resolve_resource(resource_root, *p, name, "texture", texture->texture_path, error)) return {};
        if (const auto* p = property(node->properties, "aspect_mode")) { if (*p == "ignore") texture->aspect_mode = TextureRect::AspectMode::Ignore; else if (*p == "keep") texture->aspect_mode = TextureRect::AspectMode::Keep; else if (*p == "centered") texture->aspect_mode = TextureRect::AspectMode::KeepCentered; else if (*p == "covered") texture->aspect_mode = TextureRect::AspectMode::Cover; else { set_error(error, "Node '" + name + "' has an unknown aspect_mode: " + *p); return {}; } }
        if (const auto* p = property(node->properties, "filter")) { if (*p == "nearest") texture->filter = TextureFilter::Nearest; else if (*p == "linear") texture->filter = TextureFilter::Linear; else { set_error(error, "Node '" + name + "' has an unknown texture filter: " + *p); return {}; } }
    }
    if (auto* button = node_cast<Button>(node.get())) if (const auto* p = property(node->properties, "text")) button->text = *p;
    if (auto* check_box = node_cast<CheckBox>(node.get())) {
        if (!property_bool(node->properties, "checked", false, name, check_box->checked, error)) return {};
    }
    if (auto* label = node_cast<Label>(node.get())) {
        if (const auto* p = property(node->properties, "text")) label->text = *p;
        if (!property_bool(node->properties, "autowrap", false, name, label->autowrap, error)) return {};
    }
    if (auto* line_edit = node_cast<LineEdit>(node.get())) {
        if (const auto* p = property(node->properties, "text")) line_edit->text = *p;
        if (const auto* p = property(node->properties, "placeholder")) line_edit->placeholder = *p;
        if (const auto* p = property(node->properties, "max_length")) {
            std::size_t parsed = 0;
            bool valid = !p->empty();
            for (const char digit : *p) {
                if (digit < '0' || digit > '9' ||
                    parsed > (std::numeric_limits<std::size_t>::max() -
                              static_cast<std::size_t>(digit - '0')) / 10u) {
                    valid = false;
                    break;
                }
                parsed = parsed * 10u + static_cast<std::size_t>(digit - '0');
            }
            if (!valid) { set_error(error, "Node '" + name + "' has an invalid max_length"); return {}; }
            line_edit->max_length = parsed;
        }
        if (!property_bool(node->properties, "editable", true, name, line_edit->editable, error)) return {};
    }
    if (auto* audio = node_cast<AudioStreamPlayer>(node.get())) {
        if (const auto* p = property(node->properties, "stream")) if (!resolve_resource(resource_root, *p, name, "stream", audio->stream.path, error)) return {};
        if (!property_bool(node->properties, "autoplay", false, name, audio->autoplay, error) || !property_bool(node->properties, "looping", false, name, audio->looping, error)) return {};
        if (const auto* p = property(node->properties, "output_route")) { if (*p == "main") audio->output_route.kind = AudioOutputRouteKind::Main; else if (*p == "controller") audio->output_route.kind = AudioOutputRouteKind::ControllerSpeaker; else if (*p == "wiimote") audio->output_route.kind = AudioOutputRouteKind::WiiRemoteSpeaker; else if (*p == "wiiu_gamepad") audio->output_route.kind = AudioOutputRouteKind::WiiUGamePad; else { set_error(error, "Node '" + name + "' has an unknown output_route: " + *p); return {}; } }
        if (const auto* device = property(node->properties, "output_device_id")) { uint32_t parsed = 0; bool valid = !device->empty(); for (const char digit : *device) { if (digit < '0' || digit > '9') { valid = false; break; } const uint32_t number = static_cast<uint32_t>(digit - '0'); if (parsed > (std::numeric_limits<uint32_t>::max() - number) / 10u) { valid = false; break; } parsed = parsed * 10u + number; } if (!valid) { set_error(error, "Node '" + name + "' has an invalid output_device_id"); return {}; } audio->output_route.device_id = parsed; }
    }
    if (auto* video = node_cast<VideoStreamPlayer>(node.get())) {
        if (const auto* p = property(node->properties, "stream")) if (!resolve_resource(resource_root, *p, name, "stream", video->stream.path, error)) return {};
        if (!property_bool(node->properties, "autoplay", false, name, video->autoplay, error)) return {};
    }
    if (value.isMember("children")) for (const auto& child_json : value["children"]) {
        auto child = node_from_json(child_json, depth + 1, count, resource_root, editor_ids, error);
        if (!child) return {};
        if (!node->add_child(std::move(child))) { set_error(error, "Could not attach a child node to '" + name + "'"); return {}; }
    }
    if (auto* tabs = node_cast<TabContainer>(node.get()); tabs &&
        !tabs->children().empty() && tabs->current_tab >= tabs->children().size()) {
        set_error(error, "Node '" + name + "' current_tab is outside its child page range");
        return {};
    }
    if (auto* scroll = node_cast<ScrollBox>(node.get()))
        (void)scroll->set_scroll_offset(scroll->scroll_offset);
    return node;
}

#if defined(PROTEUS_SCENE_JSON_HAS_PHYSICS3D)
bool validate_physics_joint_references(const Node& node, const Node& root, std::string& error) {
    if (const auto* joint = node.get_component<physics::PhysicsHingeJoint3DComponent>()) {
        const Node* target = root.find_by_editor_id(joint->body_b_editor_id());
        if (!target || !target->get_component<physics::PhysicsBody3DComponent>())
            return set_error(error, "Node '" + node.name + "' hinge target does not resolve to a scene physics body: " + joint->body_b_editor_id());
        if (target == &node) return set_error(error, "Node '" + node.name + "' hinge cannot target itself");
    }
    for (const auto& child : node.children()) if (!validate_physics_joint_references(*child, root, error)) return false;
    return true;
}
#endif

} // namespace

std::unique_ptr<Node> load_scene_json(const std::string& json, std::string& error,
                                      const std::string& resource_root) {
    if (json.size() > max_scene_bytes) { set_error(error, "Scene document exceeds the 16 MiB limit"); return {}; }
    Json::CharReaderBuilder builder;
    builder["allowComments"] = false; builder["failIfExtra"] = true; builder["rejectDupKeys"] = true;
    Json::Value document; std::string parse_error;
    auto reader = std::unique_ptr<Json::CharReader>(builder.newCharReader());
    if (!reader->parse(json.data(), json.data() + json.size(), &document, &parse_error)) { set_error(error, "Invalid scene JSON: " + parse_error); return {}; }
    if (!document.isObject() || !document["schema_version"].isInt() || document["schema_version"].asInt() != 1 || !document["root"].isObject()) { set_error(error, "Scene document requires schema_version 1 and an object root"); return {}; }
    for (const auto& key : document.getMemberNames())
        if (key != "schema_version" && key != "root" && key != "connections") {
            set_error(error, "Unknown scene document field: " + key); return {};
        }
    std::size_t count = 0; std::set<std::string> editor_ids;
    auto root = node_from_json(document["root"], 1, count, resource_root, editor_ids, error);
    if (!root) return {};
    if (document.isMember("connections")) {
        const auto& connections = document["connections"];
        if (!connections.isArray() || connections.size() > max_scene_nodes) {
            set_error(error, "Scene connections must be an array with at most 10000 entries");
            return {};
        }
        for (Json::ArrayIndex index = 0; index < connections.size(); ++index) {
            const auto& value = connections[index];
            if (!value.isObject() || !value["source"].isString() ||
                !value["signal"].isString() || !value["target"].isString() ||
                !value["method"].isString()) {
                set_error(error, "Scene connection requires string source, signal, target, and method fields");
                return {};
            }
            for (const auto& key : value.getMemberNames())
                if (key != "source" && key != "signal" && key != "target" && key != "method") {
                    set_error(error, "Unknown scene connection field: " + key);
                    return {};
                }
            SceneSignalConnection connection{value["source"].asString(), value["signal"].asString(),
                value["target"].asString(), value["method"].asString()};
            const Node* source = root->get_node(connection.source_path);
            const Node* target = root->get_node(connection.target_path);
            if (!source || !target) {
                set_error(error, "Scene connection source or target NodePath does not resolve");
                return {};
            }
            if (!supported_signal(*source, connection.signal)) {
                set_error(error, "Scene connection signal is not supported by its source node");
                return {};
            }
            if (!valid_method_name(connection.method)) {
                set_error(error, "Scene connection method must be an identifier");
                return {};
            }
            for (const auto& existing : root->signal_connections)
                if (existing.source_path == connection.source_path && existing.signal == connection.signal &&
                    existing.target_path == connection.target_path && existing.method == connection.method) {
                    set_error(error, "Duplicate scene signal connection");
                    return {};
                }
            root->signal_connections.push_back(std::move(connection));
        }
    }
#if defined(PROTEUS_SCENE_JSON_HAS_PHYSICS3D)
    if (!validate_physics_joint_references(*root, *root, error)) return {};
#endif
    if (root->class_name() != std::string("Node") && root->class_name() != std::string("Node2D") &&
        root->class_name() != std::string("Node3D") && root->class_name() != std::string("Control") &&
        root->class_name() != std::string("Panel") && root->class_name() != std::string("HBoxContainer") &&
        root->class_name() != std::string("VBoxContainer") && root->class_name() != std::string("TabContainer") &&
        root->class_name() != std::string("ScrollBox") &&
        root->class_name() != std::string("ColorRect") &&
        root->class_name() != std::string("WiiUGamePadViewport")) {
        set_error(error, "Scene root type must be Node, Node2D, Node3D, Control, Panel, ColorRect, HBoxContainer, VBoxContainer, TabContainer, ScrollBox, or WiiUGamePadViewport");
        return {};
    }
    error.clear(); return root;
}

std::unique_ptr<Node> load_scene_json_file(const std::string& path, std::string& error,
                                           const std::string& resource_root) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        error = "Cannot open scene document: " + path;
        return {};
    }
    input.seekg(0, std::ios::end);
    const std::streamoff length = input.tellg();
    if (length < 0 || static_cast<uint64_t>(length) > max_scene_bytes) {
        error = "Scene document exceeds the 16 MiB limit or could not be sized";
        return {};
    }
    input.seekg(0, std::ios::beg);
    std::string json(static_cast<std::size_t>(length), '\0');
    if (!json.empty() && !input.read(&json[0], static_cast<std::streamsize>(json.size()))) {
        error = "Could not read scene document: " + path;
        return {};
    }
    std::string effective_root = resource_root;
    if (effective_root.empty()) {
        const auto separator = path.find_last_of("/\\");
        if (separator != std::string::npos) {
            // Preserve filesystem roots (POSIX `/` and Windows `C:\\`).
            if (separator == 0) effective_root = path.substr(0, 1);
            else if (separator == 2 && path.size() > 2 && path[1] == ':')
                effective_root = path.substr(0, 3);
            else effective_root = path.substr(0, separator);
        }
    }
    return load_scene_json(json, error, effective_root);
}

} // namespace proteus
