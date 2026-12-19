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
#include <stdexcept>
#include <utility>
#include <vector>

namespace proteus {
namespace {

constexpr std::size_t max_scene_bytes = 16u * 1024u * 1024u;
constexpr std::size_t max_scene_depth = 128;
constexpr std::size_t max_scene_nodes = 10000;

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

void parse_components(const std::string& text, float* result, std::size_t count,
                      const std::string& field, const std::string& node_name) {
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    for (std::size_t i = 0; i < count; ++i) {
        input >> std::ws;
        if (!(input >> result[i]) || !std::isfinite(result[i]))
            throw std::runtime_error("Node '" + node_name + "' has an invalid '" + field + "' vector");
        input >> std::ws;
        if (i + 1 < count) {
            char separator = 0;
            if (!(input >> separator) || separator != ',')
                throw std::runtime_error("Node '" + node_name + "' has an invalid '" + field + "' vector");
        }
    }
    input >> std::ws;
    if (!input.eof())
        throw std::runtime_error("Node '" + node_name + "' has extra values in '" + field + "'");
}

bool property_bool(const std::map<std::string, std::string>& properties,
                   const char* key, bool fallback, const std::string& node_name) {
    const auto found = properties.find(key);
    if (found == properties.end() || found->second.empty()) return fallback;
    if (found->second == "true") return true;
    if (found->second == "false") return false;
    throw std::runtime_error("Node '" + node_name + "' property '" + key + "' must be true or false");
}

const std::string* property(const std::map<std::string, std::string>& properties, const char* key) {
    const auto found = properties.find(key);
    if (found == properties.end() || found->second.empty()) return nullptr;
    return &found->second;
}

uint16_t property_bitfield(const std::map<std::string, std::string>& properties,
                           const char* key, uint16_t fallback,
                           bool allow_zero, const std::string& node_name) {
    const auto* text = property(properties, key);
    if (!text) return fallback;
    float value[1]{};
    parse_components(*text, value, 1, key, node_name);
    if (value[0] < (allow_zero ? 0.0f : 1.0f) || value[0] > 65535.0f ||
        std::floor(value[0]) != value[0])
        throw std::runtime_error("Node '" + node_name + "' property '" + key +
                                 "' must be a valid 16-bit bitfield");
    return static_cast<uint16_t>(value[0]);
}

std::string resolve_resource(const std::string& resource_root, const std::string& relative,
                             const std::string& node_name, const char* property_name) {
    if (relative.empty()) return {};
    if (relative.front() == '/' || relative.front() == '\\' ||
        (relative.size() > 1 && relative[1] == ':'))
        throw std::runtime_error("Node '" + node_name + "' property '" + property_name +
                                 "' must be a project-relative path");

    std::vector<std::string> segments;
    std::string segment;
    auto accept_segment = [&]() {
        if (segment == "..")
            throw std::runtime_error("Node '" + node_name + "' property '" + property_name +
                                     "' cannot escape the project resource root");
        if (!segment.empty() && segment != ".") segments.push_back(segment);
        segment.clear();
    };
    for (const char value : relative) {
        if (value == '/' || value == '\\') accept_segment();
        else segment.push_back(value);
    }
    accept_segment();
    if (segments.empty()) return {};

    std::string path = resource_root;
    if (!path.empty() && path.back() != '/' && path.back() != '\\')
        path.push_back(path.find('\\') != std::string::npos && path.find('/') == std::string::npos ? '\\' : '/');
    for (std::size_t i = 0; i < segments.size(); ++i) {
        if (i) path.push_back(path.find('\\') != std::string::npos && path.find('/') == std::string::npos ? '\\' : '/');
        path += segments[i];
    }
    return path;
}

std::unique_ptr<Node> make_node(const std::string& type, const std::string& name) {
    if (type == "Node") return std::make_unique<Node>(name);
    if (type == "Node2D") return std::make_unique<Node2D>(name);
    if (type == "Node3D") return std::make_unique<Node3D>(name);
    if (type == "MeshInstance3D") return std::make_unique<MeshInstance3D>(name);
    if (type == "Camera3D") return std::make_unique<Camera3D>(name);
    if (type == "DirectionalLight3D") return std::make_unique<DirectionalLight3D>(name);
    if (type == "Control") return std::make_unique<Control>(name);
    if (type == "WiiUGamePadViewport") return std::make_unique<WiiUGamePadViewport>(name);
    if (type == "TextureRect") return std::make_unique<TextureRect>(name);
    if (type == "Button") return std::make_unique<Button>(name);
    if (type == "Label") return std::make_unique<Label>(name);
    if (type == "AudioStreamPlayer") return std::make_unique<AudioStreamPlayer>(name);
    if (type == "VideoStreamPlayer") return std::make_unique<VideoStreamPlayer>(name);
    throw std::runtime_error("Scene node type '" + type + "' has no runtime implementation");
}

template<std::size_t N>
void load_vector(const std::map<std::string, std::string>& properties, const char* key,
                 float (&values)[N], const std::string& node_name) {
    if (const auto* text = property(properties, key))
        parse_components(*text, values, N, key, node_name);
}

std::unique_ptr<Node> node_from_json(const Json::Value& value, std::size_t depth,
                                     std::size_t& count, const std::string& resource_root,
                                     std::set<std::string>& editor_ids) {
    if (depth > max_scene_depth) throw std::runtime_error("Scene node nesting exceeds 128 levels");
    if (++count > max_scene_nodes) throw std::runtime_error("Scene exceeds the 10000-node document limit");
    if (!value.isObject() || !value["type"].isString() || !value["name"].isString())
        throw std::runtime_error("Scene node requires string 'type' and 'name' fields");
    const std::string type = value["type"].asString();
    const std::string name = value["name"].asString();
    if (name.empty() || name.size() > 255)
        throw std::runtime_error("Scene node names must contain 1 to 255 characters");
    if (value.isMember("children") && !value["children"].isArray())
        throw std::runtime_error("Scene node children must be an array");

    auto node = make_node(type, name);
    if (value.isMember("id")) {
        if (!value["id"].isString() || !valid_editor_id(value["id"].asString()))
            throw std::runtime_error("Scene node 'id' must be a canonical UUID");
        node->editor_id = value["id"].asString();
        if (!editor_ids.insert(node->editor_id).second)
            throw std::runtime_error("Scene node IDs must be unique within a document");
    }
    for (const auto& key : value.getMemberNames()) {
        if (key == "type" || key == "name" || key == "id" || key == "children") continue;
        if (!valid_property_name(key))
            throw std::runtime_error("Invalid scene property name: " + key);
        if (!value[key].isString())
            throw std::runtime_error("Scene node property '" + key + "' must be a string in schema version 1");
        node->properties.emplace(key, value[key].asString());
    }

    node->visible = property_bool(node->properties, "visible", true, name);
    if (auto* node2d = dynamic_cast<Node2D*>(node.get())) {
        float position[2]{};
        float scale[2]{1, 1};
        load_vector(node->properties, "position", position, name);
        load_vector(node->properties, "scale", scale, name);
        node2d->position = {position[0], position[1]};
        node2d->scale = {scale[0], scale[1]};
        if (const auto* rotation = property(node->properties, "rotation")) {
            float value[1]{};
            parse_components(*rotation, value, 1, "rotation", name);
            node2d->rotation = value[0];
        }
#if defined(PROTEUS_SCENE_JSON_HAS_PHYSICS2D)
        if (const auto* shape = property(node->properties, "physics2d_shape")) {
            if (*shape != "box")
                throw std::runtime_error("Node '" + name + "' has an unknown physics2d_shape: " + *shape);
            float dimensions[2]{0.5f, 0.5f};
            if (const auto* value = property(node->properties, "physics2d_dimensions"))
                parse_components(*value, dimensions, 2, "physics2d_dimensions", name);
            float density[1]{1.0f};
            if (const auto* value = property(node->properties, "physics2d_density"))
                parse_components(*value, density, 1, "physics2d_density", name);
            if (dimensions[0] <= 0 || dimensions[1] <= 0 || density[0] <= 0)
                throw std::runtime_error("Node '" + name + "' has invalid physics2d box dimensions or density");
            const bool dynamic_body = property_bool(
                node->properties, "physics2d_dynamic", true, name);
            auto& body = node2d->add_component<physics::PhysicsBody2DComponent>(
                Vector2{dimensions[0], dimensions[1]}, dynamic_body, density[0]);
            body.enabled = property_bool(node->properties, "physics2d_enabled", true, name);
        }
#endif
    }
    if (auto* node3d = dynamic_cast<Node3D*>(node.get())) {
        float position[3]{};
        float scale[3]{1, 1, 1};
        float rotation[4]{0, 0, 0, 1};
        load_vector(node->properties, "position", position, name);
        load_vector(node->properties, "scale", scale, name);
        load_vector(node->properties, "rotation_quaternion", rotation, name);
        node3d->transform = transform_from_trs(
            {position[0], position[1], position[2]},
            {rotation[0], rotation[1], rotation[2], rotation[3]},
            {scale[0], scale[1], scale[2]});
#if defined(PROTEUS_SCENE_JSON_HAS_PHYSICS3D)
        if (const auto* shape = property(node->properties, "physics_shape")) {
            physics::PhysicsBody3DComponent::Shape collider_shape;
            if (*shape == "box") collider_shape = physics::PhysicsBody3DComponent::Shape::Box;
            else if (*shape == "sphere") collider_shape = physics::PhysicsBody3DComponent::Shape::Sphere;
            else if (*shape == "capsule") collider_shape = physics::PhysicsBody3DComponent::Shape::Capsule;
            else throw std::runtime_error("Node '" + name + "' has an unknown physics_shape: " + *shape);
            float dimensions[3]{0.5f, 0.5f, 0.5f};
            load_vector(node->properties, "physics_dimensions", dimensions, name);
            float mass[1]{1.0f};
            if (const auto* value = property(node->properties, "physics_mass"))
                parse_components(*value, mass, 1, "physics_mass", name);
            float friction[1]{0.5f};
            if (const auto* value = property(node->properties, "physics_friction"))
                parse_components(*value, friction, 1, "physics_friction", name);
            float restitution[1]{0.0f};
            if (const auto* value = property(node->properties, "physics_restitution"))
                parse_components(*value, restitution, 1, "physics_restitution", name);
            if (friction[0] < 0.0f || restitution[0] < 0.0f || restitution[0] > 1.0f)
                throw std::runtime_error("Node '" + name + "' has invalid physics material values");
            const uint16_t collision_layer = property_bitfield(
                node->properties, "physics_collision_layer", 1, false, name);
            const uint16_t collision_mask = property_bitfield(
                node->properties, "physics_collision_mask", 0xffff, true, name);
            auto& body = node3d->add_component<physics::PhysicsBody3DComponent>(
                collider_shape, Vector3{dimensions[0], dimensions[1], dimensions[2]}, mass[0],
                friction[0], restitution[0], collision_layer, collision_mask);
            body.enabled = property_bool(node->properties, "physics_enabled", true, name);
        }
        if (const auto* joint_type = property(node->properties, "physics_joint_type")) {
            if (*joint_type != "hinge")
                throw std::runtime_error("Node '" + name + "' has an unknown physics_joint_type: " + *joint_type);
            const auto* body_b = property(node->properties, "physics_joint_body");
            if (!body_b || !valid_editor_id(*body_b) || node3d->editor_id.empty())
                throw std::runtime_error("Node '" + name + "' hinge requires a body UUID reference and its own scene UUID");
            if (!node3d->get_component<physics::PhysicsBody3DComponent>())
                throw std::runtime_error("Node '" + name + "' hinge owner must also define physics_shape");
            float pivot_a[3]{};
            float pivot_b[3]{};
            float axis_a[3]{0, 0, 1};
            float axis_b[3]{0, 0, 1};
            load_vector(node->properties, "physics_joint_pivot_a", pivot_a, name);
            load_vector(node->properties, "physics_joint_pivot_b", pivot_b, name);
            load_vector(node->properties, "physics_joint_axis_a", axis_a, name);
            load_vector(node->properties, "physics_joint_axis_b", axis_b, name);
            const auto nonzero = [](const float (&axis)[3]) {
                return axis[0] != 0 || axis[1] != 0 || axis[2] != 0;
            };
            if (!nonzero(axis_a) || !nonzero(axis_b))
                throw std::runtime_error("Node '" + name + "' hinge axes must be nonzero");
            auto& joint = node3d->add_component<physics::PhysicsHingeJoint3DComponent>(
                *body_b, Vector3{pivot_a[0], pivot_a[1], pivot_a[2]},
                Vector3{pivot_b[0], pivot_b[1], pivot_b[2]},
                Vector3{axis_a[0], axis_a[1], axis_a[2]},
                Vector3{axis_b[0], axis_b[1], axis_b[2]});
            joint.enabled = property_bool(node->properties, "physics_joint_enabled", true, name);
        }
#endif
    }
    if (auto* camera = dynamic_cast<Camera3D*>(node.get())) {
        if (const auto* projection = property(node->properties, "projection")) {
            if (*projection == "perspective")
                camera->projection = Camera3DProjection::Perspective;
            else if (*projection == "orthographic")
                camera->projection = Camera3DProjection::Orthographic;
            else
                throw std::runtime_error("Camera3D node '" + name +
                    "' has an unknown projection mode: " + *projection);
        }
        if (const auto* field_of_view = property(node->properties, "field_of_view_degrees")) {
            float value[1]{};
            parse_components(*field_of_view, value, 1, "field_of_view_degrees", name);
            camera->field_of_view_degrees = value[0];
        }
        if (const auto* orthographic_size = property(node->properties, "orthographic_size")) {
            float value[1]{};
            parse_components(*orthographic_size, value, 1, "orthographic_size", name);
            camera->orthographic_size = value[0];
        }
        if (const auto* near_plane = property(node->properties, "near_plane")) {
            float value[1]{};
            parse_components(*near_plane, value, 1, "near_plane", name);
            camera->near_plane = value[0];
        }
        if (const auto* far_plane = property(node->properties, "far_plane")) {
            float value[1]{};
            parse_components(*far_plane, value, 1, "far_plane", name);
            camera->far_plane = value[0];
        }
        if ((camera->projection == Camera3DProjection::Perspective &&
             (camera->field_of_view_degrees <= 0 || camera->field_of_view_degrees >= 180)) ||
            (camera->projection == Camera3DProjection::Orthographic && camera->orthographic_size <= 0) ||
            camera->near_plane <= 0 ||
            camera->far_plane <= camera->near_plane)
            throw std::runtime_error("Camera3D node '" + name + "' has invalid projection values");
    }
    if (auto* light = dynamic_cast<DirectionalLight3D*>(node.get())) {
        if (const auto* color = property(node->properties, "color")) {
            float value[4]{1, 1, 1, 1};
            parse_components(*color, value, 4, "color", name);
            light->color = {value[0], value[1], value[2], value[3]};
        }
        if (const auto* energy = property(node->properties, "energy")) {
            float value[1]{};
            parse_components(*energy, value, 1, "energy", name);
            light->energy = value[0];
        }
        if (light->energy < 0)
            throw std::runtime_error("DirectionalLight3D node '" + name +
                "' has negative energy");
    }
    if (auto* mesh = dynamic_cast<MeshInstance3D*>(node.get())) {
        if (const auto* path = property(node->properties, "mesh"))
            mesh->mesh_path = resolve_resource(resource_root, *path, name, "mesh");
    }
    if (auto* ui = dynamic_cast<NodeUI*>(node.get())) {
        float position[2]{};
        float size[2]{};
        float anchors[4]{};
        float offsets[4]{};
        float minimum[2]{};
        load_vector(node->properties, "position", position, name);
        load_vector(node->properties, "size", size, name);
        load_vector(node->properties, "anchors", anchors, name);
        load_vector(node->properties, "offsets", offsets, name);
        load_vector(node->properties, "custom_minimum_size", minimum, name);
        ui->position = {position[0], position[1]};
        ui->size = {size[0], size[1]};
        ui->anchors = {anchors[0], anchors[1], anchors[2], anchors[3]};
        ui->offsets = {offsets[0], offsets[1], offsets[2], offsets[3]};
        ui->custom_minimum_size = {minimum[0], minimum[1]};
        ui->enabled = property_bool(node->properties, "enabled", true, name);
    }
    if (auto* texture = dynamic_cast<TextureRect*>(node.get())) {
        if (const auto* path = property(node->properties, "texture"))
            texture->texture_path = resolve_resource(resource_root, *path, name, "texture");
        if (const auto* aspect = property(node->properties, "aspect_mode")) {
            if (*aspect == "ignore") texture->aspect_mode = TextureRect::AspectMode::Ignore;
            else if (*aspect == "keep") texture->aspect_mode = TextureRect::AspectMode::Keep;
            else if (*aspect == "centered") texture->aspect_mode = TextureRect::AspectMode::KeepCentered;
            else if (*aspect == "covered") texture->aspect_mode = TextureRect::AspectMode::Cover;
            else throw std::runtime_error("Node '" + name + "' has an unknown aspect_mode: " + *aspect);
        }
        if (const auto* filter = property(node->properties, "filter")) {
            if (*filter == "nearest") texture->filter = TextureFilter::Nearest;
            else if (*filter == "linear") texture->filter = TextureFilter::Linear;
            else throw std::runtime_error("Node '" + name + "' has an unknown texture filter: " + *filter);
        }
    }
    if (auto* button = dynamic_cast<Button*>(node.get())) {
        if (const auto* text = property(node->properties, "text")) button->text = *text;
    }
    if (auto* label = dynamic_cast<Label*>(node.get())) {
        if (const auto* text = property(node->properties, "text")) label->text = *text;
    }
    if (auto* audio = dynamic_cast<AudioStreamPlayer*>(node.get())) {
        if (const auto* path = property(node->properties, "stream"))
            audio->stream.path = resolve_resource(resource_root, *path, name, "stream");
        audio->autoplay = property_bool(node->properties, "autoplay", false, name);
        audio->looping = property_bool(node->properties, "looping", false, name);
        if (const auto* route = property(node->properties, "output_route")) {
            if (*route == "main") audio->output_route.kind = AudioOutputRouteKind::Main;
            else if (*route == "controller") audio->output_route.kind = AudioOutputRouteKind::ControllerSpeaker;
            else if (*route == "wiimote") audio->output_route.kind = AudioOutputRouteKind::WiiRemoteSpeaker;
            else if (*route == "wiiu_gamepad") audio->output_route.kind = AudioOutputRouteKind::WiiUGamePad;
            else throw std::runtime_error("Node '" + name + "' has an unknown output_route: " + *route);
        }
        if (const auto* device = property(node->properties, "output_device_id")) {
            uint32_t value = 0;
            bool valid = !device->empty();
            for (const char digit : *device) {
                if (digit < '0' || digit > '9') {
                    valid = false;
                    break;
                }
                const uint32_t number = static_cast<uint32_t>(digit - '0');
                if (value > (std::numeric_limits<uint32_t>::max() - number) / 10u) {
                    valid = false;
                    break;
                }
                value = value * 10u + number;
            }
            if (!valid)
                throw std::runtime_error("Node '" + name + "' has an invalid output_device_id");
            audio->output_route.device_id = value;
        }
    }
    if (auto* video = dynamic_cast<VideoStreamPlayer*>(node.get())) {
        if (const auto* path = property(node->properties, "stream"))
            video->stream.path = resolve_resource(resource_root, *path, name, "stream");
        video->autoplay = property_bool(node->properties, "autoplay", false, name);
    }

    if (value.isMember("children")) {
        for (const auto& child_json : value["children"]) {
            auto child = node_from_json(child_json, depth + 1, count, resource_root, editor_ids);
            if (!node->add_child(std::move(child)))
                throw std::runtime_error("Could not attach a child node to '" + name + "'");
        }
    }
    return node;
}

#if defined(PROTEUS_SCENE_JSON_HAS_PHYSICS3D)
void validate_physics_joint_references(const Node& node, const Node& root) {
    if (const auto* joint = node.get_component<physics::PhysicsHingeJoint3DComponent>()) {
        const Node* target = root.find_by_editor_id(joint->body_b_editor_id());
        if (!target || !target->get_component<physics::PhysicsBody3DComponent>())
            throw std::runtime_error("Node '" + node.name +
                "' hinge target does not resolve to a scene physics body: " +
                joint->body_b_editor_id());
        if (target == &node)
            throw std::runtime_error("Node '" + node.name + "' hinge cannot target itself");
    }
    for (const auto& child : node.children())
        validate_physics_joint_references(*child, root);
}
#endif

} // namespace

std::unique_ptr<Node> load_scene_json(const std::string& json, std::string& error,
                                      const std::string& resource_root) {
    if (json.size() > max_scene_bytes) {
        error = "Scene document exceeds the 16 MiB limit";
        return {};
    }
    Json::CharReaderBuilder builder;
    builder["allowComments"] = false;
    builder["failIfExtra"] = true;
    builder["rejectDupKeys"] = true;
    Json::Value document;
    std::string parse_error;
    auto reader = std::unique_ptr<Json::CharReader>(builder.newCharReader());
    if (!reader->parse(json.data(), json.data() + json.size(), &document, &parse_error)) {
        error = "Invalid scene JSON: " + parse_error;
        return {};
    }
    try {
        if (!document.isObject() || !document["schema_version"].isInt() ||
            document["schema_version"].asInt() != 1 || !document["root"].isObject())
            throw std::runtime_error("Scene document requires schema_version 1 and an object root");
        for (const auto& key : document.getMemberNames())
            if (key != "schema_version" && key != "root")
                throw std::runtime_error("Unknown scene document field: " + key);
        std::size_t count = 0;
        std::set<std::string> editor_ids;
        auto root = node_from_json(document["root"], 1, count, resource_root, editor_ids);
#if defined(PROTEUS_SCENE_JSON_HAS_PHYSICS3D)
        validate_physics_joint_references(*root, *root);
#endif
        if (root->class_name() != std::string("Node") && root->class_name() != std::string("Node2D") &&
            root->class_name() != std::string("Node3D") && root->class_name() != std::string("Control") &&
            root->class_name() != std::string("WiiUGamePadViewport"))
            throw std::runtime_error("Scene root type must be Node, Node2D, Node3D, Control, or WiiUGamePadViewport");
        error.clear();
        return root;
    } catch (const std::exception& exception) {
        error = exception.what();
        return {};
    }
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
