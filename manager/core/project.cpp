#include "project.hpp"

#include <json/json.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <fstream>
#include <regex>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <tuple>

namespace proteus::host {
namespace {
std::string generate_scene_node_id() {
    static std::atomic<std::uint64_t> sequence{0};
    std::array<std::uint32_t, 4> words{};
    try {
        std::random_device random;
        for (auto& word : words) word = static_cast<std::uint32_t>(random());
    } catch (...) {
        const auto tick = static_cast<std::uint64_t>(
            std::chrono::high_resolution_clock::now().time_since_epoch().count());
        words[0] = static_cast<std::uint32_t>(tick);
        words[1] = static_cast<std::uint32_t>(tick >> 32);
        words[2] = static_cast<std::uint32_t>(sequence.load());
        words[3] = static_cast<std::uint32_t>(sequence.load() >> 32);
    }
    words[3] ^= static_cast<std::uint32_t>(sequence.fetch_add(1));
    words[1] = (words[1] & 0xffff0fffu) | 0x00004000u;
    words[2] = (words[2] & 0x3fffffffu) | 0x80000000u;
    std::ostringstream id;
    id << std::hex << std::setfill('0') << std::nouppercase
       << std::setw(8) << words[0] << '-'
       << std::setw(4) << (words[1] >> 16) << '-'
       << std::setw(4) << (words[1] & 0xffffu) << '-'
       << std::setw(4) << (words[2] >> 16) << '-'
       << std::setw(4) << (words[2] & 0xffffu)
       << std::setw(8) << words[3];
    return id.str();
}

bool valid_scene_node_id(const std::string& id) {
    if (id.size() != 36) return false;
    for (std::size_t i = 0; i < id.size(); ++i) {
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (id[i] != '-') return false;
        } else if (!std::isxdigit(static_cast<unsigned char>(id[i]))) return false;
    }
    return true;
}

bool ensure_node_ids(SceneNode& node, std::set<std::string>& used, bool& generated) {
    if (node.id.empty()) {
        do { node.id = generate_scene_node_id(); } while (!used.insert(node.id).second);
        generated = true;
    } else {
        if (!valid_scene_node_id(node.id))
            throw std::runtime_error("Scene node id must be a canonical UUID");
        if (!used.insert(node.id).second)
            throw std::runtime_error("Scene node IDs must be unique within a document");
    }
    for (auto& child : node.children) ensure_node_ids(child, used, generated);
    return generated;
}

fs::path project_file(const fs::path& root) {
    return root / "proteus.project";
}

void validate_relative_path(const std::string& value, const char* field) {
    if (value.empty()) throw std::runtime_error(std::string("Project field '") + field + "' must not be empty");
    const fs::path path(value);
    if (path.is_absolute() || path.has_root_name())
        throw std::runtime_error(std::string("Project field '") + field + "' must be relative to the project root");
    for (const auto& component : path) {
        if (component == "..")
            throw std::runtime_error(std::string("Project field '") + field + "' cannot escape the project root");
    }
}

bool cmake_links_target(const std::string& source, const std::string& target) {
    std::string clean;
    clean.reserve(source.size());
    bool quoted = false;
    bool escaped = false;
    bool comment = false;
    for (const char c : source) {
        if (comment) {
            if (c == '\n') {
                comment = false;
                clean.push_back(c);
            } else {
                clean.push_back(' ');
            }
            continue;
        }
        if (escaped) {
            clean.push_back(c);
            escaped = false;
            continue;
        }
        if (quoted && c == '\\') {
            clean.push_back(c);
            escaped = true;
            continue;
        }
        if (c == '"') quoted = !quoted;
        if (!quoted && c == '#') {
            comment = true;
            clean.push_back(' ');
            continue;
        }
        clean.push_back(c);
    }

    const auto identifier_char = [](char c) {
        const auto value = static_cast<unsigned char>(c);
        return std::isalnum(value) || c == '_';
    };
    std::size_t cursor = 0;
    while (cursor < clean.size()) {
        while (cursor < clean.size() && !identifier_char(clean[cursor])) ++cursor;
        const auto name_begin = cursor;
        while (cursor < clean.size() && identifier_char(clean[cursor])) ++cursor;
        if (name_begin == cursor) continue;
        const auto command = clean.substr(name_begin, cursor - name_begin);
        while (cursor < clean.size() && std::isspace(static_cast<unsigned char>(clean[cursor]))) ++cursor;
        if (cursor == clean.size() || clean[cursor] != '(') continue;

        const auto body_begin = ++cursor;
        int depth = 1;
        bool in_string = false;
        bool string_escape = false;
        while (cursor < clean.size() && depth > 0) {
            const char c = clean[cursor++];
            if (string_escape) {
                string_escape = false;
                continue;
            }
            if (in_string && c == '\\') {
                string_escape = true;
                continue;
            }
            if (c == '"') in_string = !in_string;
            if (in_string) continue;
            if (c == '(') ++depth;
            else if (c == ')') --depth;
        }
        if (depth != 0) break;
        std::string command_lower = command;
        std::transform(command_lower.begin(), command_lower.end(), command_lower.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (command_lower != "target_link_libraries") continue;

        const auto body = clean.substr(body_begin, cursor - body_begin - 1);
        std::size_t token_cursor = 0;
        while (token_cursor < body.size()) {
            while (token_cursor < body.size() && !identifier_char(body[token_cursor]) &&
                   body[token_cursor] != ':' && body[token_cursor] != '.' && body[token_cursor] != '-')
                ++token_cursor;
            const auto token_begin = token_cursor;
            while (token_cursor < body.size() &&
                   (identifier_char(body[token_cursor]) || body[token_cursor] == ':' ||
                    body[token_cursor] == '.' || body[token_cursor] == '-'))
                ++token_cursor;
            if (token_begin != token_cursor &&
                body.compare(token_begin, token_cursor - token_begin, target) == 0)
                return true;
        }
    }
    return false;
}

void validate(const ProjectMetadata& metadata) {
    if (metadata.schema_version != 1) throw std::runtime_error("Unsupported Proteus project schema version");
    if (metadata.title.empty()) throw std::runtime_error("Project title is required");
    if (!std::regex_match(metadata.application_id, std::regex("[A-Z0-9]{9}")))
        throw std::runtime_error("Project application_id must contain 9 uppercase letters or digits");
    static const std::regex semantic_version(
        R"(^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(-[0-9A-Za-z-]+(\.[0-9A-Za-z-]+)*)?(\+[0-9A-Za-z-]+(\.[0-9A-Za-z-]+)*)?$)");
    if (!std::regex_match(metadata.version, semantic_version))
        throw std::runtime_error("Project version must use semantic version format (MAJOR.MINOR.PATCH)");
    if (metadata.project_type != "game" && metadata.project_type != "application" && metadata.project_type != "library")
        throw std::runtime_error("Project type must be game, application, or library");
    validate_relative_path(metadata.entry_point, "entry_point");
    validate_relative_path(metadata.main_scene, "main_scene");
    if (metadata.asset_roots.empty()) throw std::runtime_error("At least one project asset root is required");
    for (const auto& asset_root : metadata.asset_roots) validate_relative_path(asset_root, "asset_roots");
}

Json::Value to_json(const ProjectMetadata& metadata) {
    validate(metadata);
    Json::Value root(Json::objectValue);
    root["schema_version"] = metadata.schema_version;
    Json::Value project(Json::objectValue);
    project["title"] = metadata.title;
    project["description"] = metadata.description;
    project["version"] = metadata.version;
    project["author"] = metadata.author;
    project["license"] = metadata.license;
    project["type"] = metadata.project_type;
    project["engine"] = metadata.engine;
    project["engine_version"] = metadata.engine_version;
    project["application_id"] = metadata.application_id;
    project["language"] = metadata.language;
    project["entry_point"] = metadata.entry_point;
    project["main_scene"] = metadata.main_scene;
    root["project"] = std::move(project);
    Json::Value assets(Json::objectValue);
    for (const auto& asset_root : metadata.asset_roots) assets["roots"].append(asset_root);
    root["assets"] = std::move(assets);
    Json::Value build(Json::objectValue);
    build["system"] = "CMake";
    build["target"] = "proteus_app";
    build["default_configuration"] = "Release";
    root["build"] = std::move(build);
    return root;
}

std::string required_string(const Json::Value& object, const char* key) {
    if (!object.isMember(key) || !object[key].isString())
        throw std::runtime_error(std::string("Project manifest requires string field '") + key + "'");
    return object[key].asString();
}

}

ProjectMetadata default_project_metadata(const fs::path& project_root) {
    ProjectMetadata metadata;
    metadata.title = project_root.filename().string();
    if (metadata.title.empty()) metadata.title = "Proteus Project";
    metadata.engine_version = PROTEUS_ENGINE_VERSION;
    std::uint32_t hash = 2166136261u;
    for (const unsigned char c : metadata.title) hash = (hash ^ c) * 16777619u;
    std::ostringstream applicationId;
    applicationId << 'P' << std::uppercase << std::hex << std::setw(8)
                  << std::setfill('0') << hash;
    metadata.application_id = applicationId.str();
    return metadata;
}

SceneNode make_default_scene_node(std::string type, std::string name) {
    SceneNode node;
    node.type = std::move(type);
    node.name = name.empty() ? node.type : std::move(name);
    auto& properties = node.properties;
    const auto set = [&](const char* key, const char* value) { properties.emplace(key, value); };
    if (node.type == "Node2D") {
        set("position", "0,0"); set("scale", "1,1"); set("rotation", "0");
    } else if (node.type == "Node3D" || node.type == "MeshInstance3D" ||
               node.type == "Camera3D" || node.type == "DirectionalLight3D") {
        set("position", "0,0,0"); set("scale", "1,1,1");
        set("rotation_quaternion", "0,0,0,1");
    }

    const auto set_control = [&](const char* width, const char* height) {
        set("position", "0,0");
        const std::string size = std::string(width) + "," + height;
        properties["size"] = size;
        set("anchors", "0,0,0,0"); set("offsets", "0,0,0,0");
        set("custom_minimum_size", "0,0"); set("expand_horizontal", "false");
        set("expand_vertical", "false"); set("enabled", "true");
    };
    if (node.type == "Control") set_control("160", "48");
    else if (node.type == "Panel") {
        set_control("240", "160"); set("background_color", "0.105,0.108,0.116,1");
        set("border_color", "0.28,0.29,0.31,1"); set("border_width", "1");
    } else if (node.type == "ColorRect") {
        set_control("160", "64"); set("color", "0.8,0.2,0.25,1");
    }
    else if (node.type == "HBoxContainer" || node.type == "VBoxContainer") {
        set_control("320", "240"); set("separation", "8"); set("padding", "8");
        set("main_alignment", "begin"); set("cross_alignment", "fill");
        set("fill_cross_axis", "true");
    }
    else if (node.type == "TabContainer") {
        set_control("320", "240"); set("current_tab", "0"); set("tab_bar_height", "28");
    } else if (node.type == "ScrollBox") {
        set_control("240", "180"); set("vertical_scrolling", "true");
        set("horizontal_scrolling", "false"); set("show_scrollbar", "true");
        set("wheel_step", "42");
    } else if (node.type == "ItemList") {
        set_control("240", "180"); set("items", ""); set("selected", "-1");
        set("row_height", "32");
    } else if (node.type == "TextureRect") {
        set_control("128", "128"); set("aspect_mode", "keep"); set("filter", "linear");
    } else if (node.type == "Button") set_control("144", "44");
    else if (node.type == "CheckBox") {
        set_control("160", "36"); set("checked", "false");
    } else if (node.type == "Label") {
        set_control("160", "32"); set("autowrap", "false");
    } else if (node.type == "LineEdit") {
        set_control("200", "40"); set("editable", "true"); set("max_length", "0");
    } else if (node.type == "WiiUGamePadViewport") {
        set_control("0", "0"); properties["anchors"] = "0,0,1,1";
    }

    if (node.type == "Camera3D") {
        set("projection", "perspective"); set("field_of_view_degrees", "75");
        set("near_plane", "0.05"); set("far_plane", "4000");
    } else if (node.type == "DirectionalLight3D") {
        set("color", "1,1,1,1"); set("energy", "1");
    } else if (node.type == "AudioStreamPlayer") {
        set("autoplay", "false"); set("looping", "false"); set("output_route", "main");
    } else if (node.type == "VideoStreamPlayer") set("autoplay", "false");
    return node;
}

std::vector<ProjectFeatureStatus> inspect_project_features(
    const SceneDocument& scene, const std::string& platform,
    const std::string& root_cmake_text, bool build_verified) {
    bool needs_ui = false;
    bool needs_image = false;
    bool needs_font = false;
    bool needs_audio = false;
    bool needs_video = false;
    bool needs_gltf = false;
    bool needs_physics2d = false;
    bool needs_physics3d = false;
    bool needs_wiiu_gamepad = false;
    bool needs_input = false;

    auto visit = [&](auto&& self, const SceneNode& node) -> void {
        const auto property = [&node](const char* key) -> const std::string& {
            static const std::string empty;
            const auto found = node.properties.find(key);
            return found == node.properties.end() ? empty : found->second;
        };
        const bool ui_node = node.type == "Control" || node.type == "Panel" ||
            node.type == "ColorRect" ||
            node.type == "HBoxContainer" || node.type == "VBoxContainer" ||
            node.type == "TabContainer" || node.type == "ScrollBox" || node.type == "ItemList" ||
            node.type == "TextureRect" || node.type == "ColorRect" || node.type == "Button" ||
            node.type == "CheckBox" || node.type == "Label" ||
            node.type == "LineEdit" || node.type == "WiiUGamePadViewport";
        needs_ui = needs_ui || ui_node;
        needs_image = needs_image || (node.type == "TextureRect" && !property("texture").empty());
        needs_font = needs_font || ((node.type == "Label" || node.type == "Button" ||
            node.type == "CheckBox") && !property("text").empty()) ||
            (node.type == "ItemList" && !property("items").empty()) ||
            (node.type == "LineEdit" && (!property("text").empty() || !property("placeholder").empty()));
        needs_audio = needs_audio || node.type == "AudioStreamPlayer";
        needs_video = needs_video || node.type == "VideoStreamPlayer";
        needs_wiiu_gamepad = needs_wiiu_gamepad || node.type == "WiiUGamePadViewport";
        needs_input = needs_input || node.type == "Button" || node.type == "CheckBox" ||
            node.type == "LineEdit" || node.type == "ScrollBox" || node.type == "ItemList" ||
            (node.type == "WiiUGamePadViewport" && platform == "wiiu");
        if (node.type == "MeshInstance3D") {
            auto mesh_path = property("mesh");
            std::transform(mesh_path.begin(), mesh_path.end(), mesh_path.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            needs_gltf = needs_gltf ||
                (mesh_path.size() >= 5 && mesh_path.compare(mesh_path.size() - 5, 5, ".gltf") == 0) ||
                (mesh_path.size() >= 4 && mesh_path.compare(mesh_path.size() - 4, 4, ".glb") == 0);
        }
        needs_physics2d = needs_physics2d || (node.type == "Node2D" &&
            !property("physics2d_shape").empty() && property("physics2d_enabled") != "false");
        needs_physics3d = needs_physics3d ||
            ((node.type == "Node3D" || node.type == "MeshInstance3D") &&
             !property("physics_shape").empty());
        for (const auto& child : node.children) self(self, child);
    };
    visit(visit, scene.root);

    const auto ui_target = [&]() -> std::string {
        if (platform == "gamecube" || platform == "wii") return "proteus-ui-gx";
        if (platform == "wiiu") return "proteus-ui-gx2";
        if (platform == "ps3") return "proteus-ui-rsx";
        if (platform == "linux" || platform == "android" || platform == "xbox" ||
            platform == "psp" || platform == "vita") return "proteus-ui-sdl2";
        return {};
    };
    const auto input_target = [&]() -> std::string {
        if (platform == "gamecube") return "proteus-input-pad";
        if (platform == "wii") return "proteus-input-wpad";
        if (platform == "wiiu") return "proteus-input-wiiu";
        if (platform == "ps3") return "proteus-input-ps3";
        if (platform == "linux" || platform == "android" || platform == "xbox" ||
            platform == "psp" || platform == "vita") return "proteus-sdl2";
        return {};
    };
    const std::string audio_target = platform == "linux" || platform == "android" ||
        platform == "gamecube" || platform == "wii" || platform == "wiiu" ||
        platform == "ps3" || platform == "xbox" ? "proteus-ui-sdl2" : "";
    std::vector<ProjectFeatureStatus> result{
        {"proteus-ui", "NodeUI", ui_target(), needs_ui, false, false},
        {"proteus-image", "Image textures", "proteus-sdl2-image", needs_image, false, false},
        {"proteus-font", "Font rendering", "proteus-sdl2-ttf", needs_font, false, false},
        {"proteus-audio", "Audio playback", audio_target, needs_audio, false, false},
        {"proteus-video", "Video playback", "proteus-ffmpeg-video", needs_video, false, false},
        {"proteus-gltf", "glTF models", "proteus-scene-gltf", needs_gltf, false, false},
        {"proteus-physics2d", "2D physics", "proteus-physics2d-scene", needs_physics2d, false, false},
        {"proteus-physics3d", "3D physics", "proteus-physics3d-scene", needs_physics3d, false, false},
        {"proteus-wiiu-gamepad", "Wii U GamePad output", "",
         needs_wiiu_gamepad && platform == "wiiu", false, false},
        {"proteus-input", "Controller and UI input", input_target(), needs_input, false, false}
    };
    for (auto& feature : result) {
        if (feature.target.empty()) continue;
        const std::string qualified_target = "Proteus::" + feature.target;
        feature.linked = cmake_links_target(root_cmake_text, qualified_target) ||
                         cmake_links_target(root_cmake_text, feature.target);
        feature.verified = feature.required && feature.linked && build_verified;
    }
    return result;
}

ProjectMetadata load_project_metadata(const fs::path& project_root) {
    std::ifstream input(project_file(project_root));
    if (!input) throw std::runtime_error("No proteus.project file in " + project_root.string());
    Json::CharReaderBuilder builder;
    builder["allowComments"] = false;
    builder["failIfExtra"] = true;
    Json::Value root;
    std::string errors;
    if (!Json::parseFromStream(builder, input, &root, &errors))
        throw std::runtime_error("Invalid proteus.project: " + errors);
    if (!root.isObject() || !root["schema_version"].isInt() || !root["project"].isObject())
        throw std::runtime_error("Invalid proteus.project: expected schema_version and project object");
    ProjectMetadata metadata;
    metadata.schema_version = root["schema_version"].asInt();
    const auto& project = root["project"];
    metadata.title = required_string(project, "title");
    metadata.description = required_string(project, "description");
    metadata.version = required_string(project, "version");
    metadata.author = required_string(project, "author");
    metadata.license = required_string(project, "license");
    metadata.project_type = required_string(project, "type");
    metadata.engine = required_string(project, "engine");
    metadata.engine_version = required_string(project, "engine_version");
    metadata.application_id = project.isMember("application_id")
        ? required_string(project, "application_id") : default_project_metadata(project_root).application_id;
    metadata.language = required_string(project, "language");
    metadata.entry_point = required_string(project, "entry_point");
    metadata.main_scene = required_string(project, "main_scene");
    if (!root["assets"].isObject() || !root["assets"]["roots"].isArray())
        throw std::runtime_error("Project manifest requires assets.roots array");
    metadata.asset_roots.clear();
    for (const auto& item : root["assets"]["roots"]) {
        if (!item.isString()) throw std::runtime_error("Project asset roots must contain strings");
        metadata.asset_roots.push_back(item.asString());
    }
    validate(metadata);
    return metadata;
}

void save_project_metadata(const fs::path& project_root, const ProjectMetadata& metadata) {
    if (!fs::is_directory(project_root)) throw std::runtime_error("Project root is not a directory: " + project_root.string());
    const auto root = to_json(metadata);
    Json::StreamWriterBuilder builder;
    builder["indentation"] = "  ";
    const auto destination = project_file(project_root);
    const auto temporary = fs::path(destination.string() + ".tmp");
    {
        std::ofstream output(temporary, std::ios::trunc);
        if (!output) throw std::runtime_error("Cannot write project metadata: " + temporary.string());
        output << Json::writeString(builder, root) << '\n';
        output.close();
        if (!output) {
            std::error_code ignored;
            fs::remove(temporary, ignored);
            throw std::runtime_error("Failed writing project metadata: " + temporary.string());
        }
    }
    std::error_code error;
    fs::rename(temporary, destination, error);
    if (error) {
        fs::remove(temporary);
        throw std::runtime_error("Cannot publish project metadata: " + error.message());
    }
}

namespace {
bool scene_node_type(const std::string& type) {
    static const std::vector<std::string> types{
        // Keep legacy document types in the host model so open/save does not
        // erase them; the runtime Inspector picker exposes only implemented nodes.
        "Node", "Node2D", "Node3D", "Control", "Sprite2D", "MeshInstance3D",
        "Panel", "ColorRect", "HBoxContainer", "VBoxContainer", "TabContainer", "ScrollBox", "ItemList", "TextureRect", "AudioStreamPlayer", "VideoStreamPlayer", "Label", "Button", "CheckBox", "LineEdit",
        "Camera3D", "DirectionalLight3D", "WiiUGamePadViewport", "Window"};
    return std::find(types.begin(), types.end(), type) != types.end();
}

void validate_scene_node(const SceneNode& node, std::size_t depth, std::size_t& count) {
    if (depth > 128) throw std::runtime_error("Scene node nesting exceeds 128 levels");
    if (++count > 10000) throw std::runtime_error("Scene exceeds the 10000-node document limit");
    if (!scene_node_type(node.type)) throw std::runtime_error("Unsupported scene node type: " + node.type);
    if (node.name.empty() || node.name.size() > 255)
        throw std::runtime_error("Scene node names must contain 1 to 255 characters");
    if (!valid_scene_node_id(node.id)) throw std::runtime_error("Scene node id must be a canonical UUID");
    for (const auto& property : node.properties) {
        if (property.first.empty() || !(std::isalpha(static_cast<unsigned char>(property.first[0])) || property.first[0] == '_'))
            throw std::runtime_error("Scene property names must start with a letter or underscore");
        for (const unsigned char c : property.first)
            if (!(std::isalnum(c) || c == '_')) throw std::runtime_error("Invalid scene property name: " + property.first);
        if (property.first == "type" || property.first == "name" ||
            property.first == "id" || property.first == "children")
            throw std::runtime_error("Scene property uses a reserved field name: " + property.first);
    }
    for (const auto& child : node.children) validate_scene_node(child, depth + 1, count);
}

const SceneNode* resolve_scene_node(const SceneNode& root, const std::string& path) {
    if (path.empty()) return nullptr;
    const bool absolute = path.front() == '/';
    const SceneNode* current = &root;
    std::size_t offset = absolute ? 1u : 0u;
    bool first_segment = true;
    while (offset <= path.size()) {
        const auto separator = path.find('/', offset);
        const auto end = separator == std::string::npos ? path.size() : separator;
        const auto segment = path.substr(offset, end - offset);
        offset = end + 1;
        if (segment.empty() || segment == ".") {
            if (separator == std::string::npos) break;
            continue;
        }
        if (absolute && first_segment && segment == "root") {
            if (separator == std::string::npos) break;
            continue;
        }
        if (absolute && first_segment && segment == root.name) {
            first_segment = false;
            if (separator == std::string::npos) break;
            continue;
        }
        first_segment = false;
        if (segment == "..") return nullptr; // SceneDocument paths start at the root.
        const auto found = std::find_if(current->children.begin(), current->children.end(),
            [&segment](const SceneNode& child) { return child.name == segment; });
        if (found == current->children.end()) return nullptr;
        current = &*found;
        if (separator == std::string::npos) break;
    }
    return current;
}

void validate_scene_connections(const SceneDocument& scene) {
    if (scene.connections.size() > 10000)
        throw std::runtime_error("Scene exceeds the 10000-connection document limit");
    std::set<std::tuple<std::string, std::string, std::string, std::string>> unique;
    for (const auto& connection : scene.connections) {
        const auto* source = resolve_scene_node(scene.root, connection.source_path);
        const auto* target = resolve_scene_node(scene.root, connection.target_path);
        if (!source || !target)
            throw std::runtime_error("Scene signal connection contains an unresolved NodePath");
        const bool supported = (source->type == "CheckBox" &&
            (connection.signal == "pressed" || connection.signal == "toggled")) ||
            (source->type == "Button" && connection.signal == "pressed") ||
            (source->type == "TabContainer" && connection.signal == "tab_changed") ||
            (source->type == "ScrollBox" && connection.signal == "scrolled") ||
            (source->type == "ItemList" && connection.signal == "item_selected") ||
            (source->type == "LineEdit" && (connection.signal == "text_changed" ||
                                               connection.signal == "text_submitted"));
        if (!supported)
            throw std::runtime_error("Unsupported signal '" + connection.signal +
                                     "' for scene node type '" + source->type + "'");
        if (connection.method.empty()) throw std::runtime_error("Scene signal method cannot be empty");
        for (std::size_t i = 0; i < connection.method.size(); ++i) {
            const auto c = static_cast<unsigned char>(connection.method[i]);
            const bool valid = std::isalpha(c) || c == '_' || (i > 0 && std::isdigit(c));
            if (!valid) throw std::runtime_error("Scene signal method must be an identifier");
        }
        if (!unique.emplace(connection.source_path, connection.signal,
                            connection.target_path, connection.method).second)
            throw std::runtime_error("Duplicate scene signal connection");
    }
}

SceneNode scene_node_from_json(const Json::Value& value, std::size_t depth, std::size_t& count) {
    if (depth > 128) throw std::runtime_error("Scene node nesting exceeds 128 levels");
    if (++count > 10000) throw std::runtime_error("Scene exceeds the 10000-node document limit");
    if (!value.isObject() || !value["type"].isString() || !value["name"].isString())
        throw std::runtime_error("Scene node requires string 'type' and 'name' fields");
    SceneNode node;
    node.type = value["type"].asString();
    node.name = value["name"].asString();
    if (value.isMember("id")) {
        if (!value["id"].isString()) throw std::runtime_error("Scene node 'id' must be a UUID string");
        node.id = value["id"].asString();
        if (!valid_scene_node_id(node.id)) throw std::runtime_error("Scene node id must be a canonical UUID");
    }
    for (const auto& key : value.getMemberNames()) {
        if (key == "type" || key == "name" || key == "id" || key == "children") continue;
        if (!value[key].isString())
            throw std::runtime_error("Scene node property '" + key + "' must be a string in schema version 1");
        node.properties.emplace(key, value[key].asString());
    }
    if (value.isMember("children")) {
        if (!value["children"].isArray()) throw std::runtime_error("Scene node children must be an array");
        for (const auto& child : value["children"])
            node.children.push_back(scene_node_from_json(child, depth + 1, count));
    }
    if (!scene_node_type(node.type)) throw std::runtime_error("Unsupported scene node type: " + node.type);
    if (node.name.empty() || node.name.size() > 255)
        throw std::runtime_error("Scene node names must contain 1 to 255 characters");
    return node;
}

Json::Value scene_node_to_json(const SceneNode& node) {
    Json::Value value(Json::objectValue);
    value["type"] = node.type;
    value["name"] = node.name;
    value["id"] = node.id;
    for (const auto& property : node.properties) value[property.first] = property.second;
    Json::Value children(Json::arrayValue);
    for (const auto& child : node.children) children.append(scene_node_to_json(child));
    value["children"] = std::move(children);
    return value;
}

bool scene_node_equal(const SceneNode& left, const SceneNode& right) {
    if (left.type != right.type || left.name != right.name || left.id != right.id ||
        left.properties != right.properties || left.children.size() != right.children.size())
        return false;
    for (std::size_t i = 0; i < left.children.size(); ++i)
        if (!scene_node_equal(left.children[i], right.children[i])) return false;
    return true;
}

SceneNode* scene_node_at_path(SceneDocument& scene, const std::vector<std::size_t>& path) {
    SceneNode* node = &scene.root;
    for (const auto index : path) {
        if (index >= node->children.size()) return nullptr;
        node = &node->children[index];
    }
    return node;
}

std::string scene_node_reference_at(const SceneDocument& scene,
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

fs::path scene_file_path(const fs::path& project_root, const std::string& relative_path) {
    validate_relative_path(relative_path, "scene path");
    std::error_code error;
    const auto root = fs::canonical(project_root, error);
    if (error || !fs::is_directory(root)) throw std::runtime_error("Scene project root is not a directory");
    const auto candidate = fs::weakly_canonical(root / fs::path(relative_path), error);
    if (error) throw std::runtime_error("Cannot resolve scene path: " + error.message());
    if (candidate == root || candidate.filename().empty())
        throw std::runtime_error("Scene path must name a file inside the project root");
    auto rootPart = root.begin();
    auto pathPart = candidate.begin();
    for (; rootPart != root.end() && pathPart != candidate.end(); ++rootPart, ++pathPart)
        if (*rootPart != *pathPart) break;
    if (rootPart != root.end()) throw std::runtime_error("Scene path resolves outside the project root");
    return candidate;
}
}

void rewrite_scene_node_path_prefix(SceneDocument& scene, const std::string& old_prefix,
                                    const std::string& new_prefix) {
    if (old_prefix.empty() || old_prefix == new_prefix) return;
    const auto rewrite = [&](std::string& reference) {
        if (reference == old_prefix) {
            reference = new_prefix;
        } else if (reference.size() > old_prefix.size() &&
                   reference.compare(0, old_prefix.size(), old_prefix) == 0 &&
                   reference[old_prefix.size()] == '/') {
            reference = new_prefix + reference.substr(old_prefix.size());
        }
    };
    for (auto& connection : scene.connections) {
        rewrite(connection.source_path);
        rewrite(connection.target_path);
    }
}

SceneHistory::SceneHistory(std::size_t limit) : limit_(std::max<std::size_t>(1, limit)) {}

void SceneHistory::reset(const SceneDocument& scene) {
    snapshots_.assign(1, scene);
    cursor_ = 0;
}

bool SceneHistory::record(const SceneDocument& scene) {
    if (snapshots_.empty()) {
        reset(scene);
        return true;
    }
    if (scene_documents_equal(snapshots_[cursor_], scene)) return false;
    snapshots_.erase(snapshots_.begin() + static_cast<std::ptrdiff_t>(cursor_ + 1), snapshots_.end());
    snapshots_.push_back(scene);
    cursor_ = snapshots_.size() - 1;
    if (snapshots_.size() > limit_) {
        snapshots_.erase(snapshots_.begin());
        --cursor_;
    }
    return true;
}

bool SceneHistory::undo(SceneDocument& scene) {
    if (!can_undo()) return false;
    scene = snapshots_[--cursor_];
    return true;
}

bool SceneHistory::redo(SceneDocument& scene) {
    if (!can_redo()) return false;
    scene = snapshots_[++cursor_];
    return true;
}

bool SceneHistory::can_undo() const noexcept { return !snapshots_.empty() && cursor_ > 0; }
bool SceneHistory::can_redo() const noexcept { return !snapshots_.empty() && cursor_ + 1 < snapshots_.size(); }

bool scene_documents_equal(const SceneDocument& left, const SceneDocument& right) {
    if (left.schema_version != right.schema_version || !scene_node_equal(left.root, right.root) ||
        left.connections.size() != right.connections.size()) return false;
    for (std::size_t i = 0; i < left.connections.size(); ++i) {
        const auto& a = left.connections[i];
        const auto& b = right.connections[i];
        if (a.source_path != b.source_path || a.signal != b.signal ||
            a.target_path != b.target_path || a.method != b.method) return false;
    }
    return true;
}

bool ensure_scene_node_ids(SceneDocument& scene) {
    std::set<std::string> used;
    bool generated = false;
    ensure_node_ids(scene.root, used, generated);
    if (generated) scene.requires_save = true;
    return generated;
}

bool move_scene_node(SceneDocument& scene, std::vector<std::size_t>& node_path,
                     SceneNodeMove operation) {
    if (node_path.empty() || !scene_node_at_path(scene, node_path)) return false;
    const std::string old_reference = scene_node_reference_at(scene, node_path);
    const auto update_references = [&]() {
        rewrite_scene_node_path_prefix(scene, old_reference,
                                       scene_node_reference_at(scene, node_path));
    };
    auto parent_path = node_path;
    const std::size_t index = parent_path.back();
    parent_path.pop_back();
    SceneNode* parent = scene_node_at_path(scene, parent_path);
    if (!parent || index >= parent->children.size()) return false;

    if (operation == SceneNodeMove::Up || operation == SceneNodeMove::Down) {
        const std::size_t target = operation == SceneNodeMove::Up
            ? (index == 0 ? index : index - 1) : index + 1;
        if ((operation == SceneNodeMove::Up && index == 0) || target >= parent->children.size())
            return false;
        std::swap(parent->children[index], parent->children[target]);
        node_path.back() = target;
        update_references();
        return true;
    }

    if (operation == SceneNodeMove::IntoPreviousSibling) {
        if (index == 0) return false;
        const std::size_t new_parent_index = index - 1;
        SceneNode moving = std::move(parent->children[index]);
        parent->children.erase(parent->children.begin() + static_cast<std::ptrdiff_t>(index));
        SceneNode& new_parent = parent->children[new_parent_index];
        const std::size_t child_index = new_parent.children.size();
        new_parent.children.push_back(std::move(moving));
        node_path = parent_path;
        node_path.push_back(new_parent_index);
        node_path.push_back(child_index);
        update_references();
        return true;
    }

    if (operation == SceneNodeMove::OutToGrandparent) {
        if (parent_path.empty()) return false;
        auto grandparent_path = parent_path;
        const std::size_t parent_index = grandparent_path.back();
        grandparent_path.pop_back();
        SceneNode* grandparent = scene_node_at_path(scene, grandparent_path);
        if (!grandparent || parent_index >= grandparent->children.size()) return false;
        SceneNode moving = std::move(parent->children[index]);
        parent->children.erase(parent->children.begin() + static_cast<std::ptrdiff_t>(index));
        const std::size_t new_index = parent_index + 1;
        grandparent->children.insert(grandparent->children.begin() +
            static_cast<std::ptrdiff_t>(new_index), std::move(moving));
        node_path = std::move(grandparent_path);
        node_path.push_back(new_index);
        update_references();
        return true;
    }
    return false;
}

SceneDocument load_scene_document(const fs::path& project_root, const std::string& relative_path) {
    const auto path = scene_file_path(project_root, relative_path);
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Cannot open scene document: " + path.string());
    Json::CharReaderBuilder builder;
    builder["allowComments"] = false;
    builder["failIfExtra"] = true;
    Json::Value value;
    std::string errors;
    if (!Json::parseFromStream(builder, input, &value, &errors))
        throw std::runtime_error("Invalid scene document: " + errors);
    if (!value.isObject() || !value["schema_version"].isInt() || value["schema_version"].asInt() != 1 ||
        !value["root"].isObject())
        throw std::runtime_error("Scene document requires schema_version 1 and a root node");
    SceneDocument scene;
    std::size_t count = 0;
    scene.root = scene_node_from_json(value["root"], 1, count);
    if (value.isMember("connections")) {
        const auto& connections = value["connections"];
        if (!connections.isArray() || connections.size() > 10000)
            throw std::runtime_error("Scene connections must be an array with at most 10000 entries");
        for (const auto& item : connections) {
            if (!item.isObject() || !item["source"].isString() || !item["signal"].isString() ||
                !item["target"].isString() || !item["method"].isString())
                throw std::runtime_error("Scene connection requires string source, signal, target, and method fields");
            for (const auto& key : item.getMemberNames())
                if (key != "source" && key != "signal" && key != "target" && key != "method")
                    throw std::runtime_error("Unknown scene connection field: " + key);
            scene.connections.push_back({item["source"].asString(), item["signal"].asString(),
                item["target"].asString(), item["method"].asString()});
        }
    }
    ensure_scene_node_ids(scene);
    std::size_t validationCount = 0;
    validate_scene_node(scene.root, 1, validationCount);
    validate_scene_connections(scene);
    if (scene.root.type != "Node" && scene.root.type != "Node2D" &&
        scene.root.type != "Node3D" && scene.root.type != "Control")
        throw std::runtime_error("Scene root type must be Node, Node2D, Node3D, or Control");
    return scene;
}

void save_scene_document(const fs::path& project_root, const std::string& relative_path,
                         const SceneDocument& scene) {
    if (scene.schema_version != 1) throw std::runtime_error("Unsupported Proteus scene schema version");
    SceneDocument normalized = scene;
    ensure_scene_node_ids(normalized);
    std::size_t count = 0;
    validate_scene_node(normalized.root, 1, count);
    validate_scene_connections(normalized);
    if (normalized.root.type != "Node" && normalized.root.type != "Node2D" &&
        normalized.root.type != "Node3D" && normalized.root.type != "Control")
        throw std::runtime_error("Scene root type must be Node, Node2D, Node3D, or Control");
    const auto destination = scene_file_path(project_root, relative_path);
    fs::create_directories(destination.parent_path());
    const auto temporary = fs::path(destination.string() + ".tmp");
    Json::Value value(Json::objectValue);
    value["schema_version"] = scene.schema_version;
    value["root"] = scene_node_to_json(normalized.root);
    if (!normalized.connections.empty()) {
        Json::Value connections(Json::arrayValue);
        for (const auto& connection : normalized.connections) {
            Json::Value item(Json::objectValue);
            item["source"] = connection.source_path;
            item["signal"] = connection.signal;
            item["target"] = connection.target_path;
            item["method"] = connection.method;
            connections.append(std::move(item));
        }
        value["connections"] = std::move(connections);
    }
    Json::StreamWriterBuilder builder;
    builder["indentation"] = "  ";
    {
        std::ofstream output(temporary, std::ios::trunc);
        if (!output) throw std::runtime_error("Cannot write scene document: " + temporary.string());
        output << Json::writeString(builder, value) << '\n';
        output.close();
        if (!output) {
            std::error_code ignored;
            fs::remove(temporary, ignored);
            throw std::runtime_error("Failed writing scene document: " + temporary.string());
        }
    }
    std::error_code error;
    fs::rename(temporary, destination, error);
    if (error) {
        fs::remove(temporary);
        throw std::runtime_error("Cannot publish scene document: " + error.message());
    }
}

namespace {
std::string hex_path_key(const std::string& value) {
    static constexpr char digits[] = "0123456789abcdef";
    std::string encoded;
    encoded.reserve(value.size() * 2);
    for (const unsigned char byte : value) {
        encoded.push_back(digits[byte >> 4]);
        encoded.push_back(digits[byte & 0x0f]);
    }
    return encoded.empty() ? "00" : encoded;
}

void append_key_path(fs::path& path, const std::string& key) {
    constexpr std::size_t component_limit = 120;
    for (std::size_t offset = 0; offset < key.size(); offset += component_limit)
        path /= key.substr(offset, component_limit);
}
}

fs::path scene_recovery_file(const fs::path& state_root, const fs::path& project_root,
                             const std::string& relative_scene_path) {
    validate_relative_path(relative_scene_path, "scene recovery path");
    const auto absolute_project = fs::absolute(project_root).lexically_normal();
    fs::path directory = state_root / "recovery";
    append_key_path(directory, hex_path_key(absolute_project.generic_string()));
    directory /= "scenes";
    append_key_path(directory, hex_path_key(fs::path(relative_scene_path).generic_string()));
    return directory / "snapshot.scene.json";
}

void save_scene_recovery(const fs::path& recovery_file, const SceneDocument& scene) {
    const auto directory = recovery_file.parent_path();
    fs::create_directories(directory);
    save_scene_document(directory, recovery_file.filename().string(), scene);
}

std::optional<SceneDocument> load_scene_recovery(const fs::path& recovery_file) {
    std::error_code error;
    const bool exists = fs::exists(recovery_file, error);
    if (error) throw std::runtime_error("Cannot inspect scene recovery file: " + error.message());
    if (!exists) return std::nullopt;
    return load_scene_document(recovery_file.parent_path(), recovery_file.filename().string());
}

void clear_scene_recovery(const fs::path& recovery_file) {
    std::error_code error;
    fs::remove(recovery_file, error);
    if (error == std::errc::no_such_file_or_directory) return;
    if (error) throw std::runtime_error("Cannot remove scene recovery file: " + error.message());
}

namespace {
std::size_t scene_subtree_size(const SceneNode& node) {
    std::size_t count = 1;
    for (const auto& child : node.children) count += scene_subtree_size(child);
    return count;
}

std::size_t filter_scene_children(SceneNode& node, const std::string& platform) {
    std::size_t removed = 0;
    for (auto it = node.children.begin(); it != node.children.end();) {
        std::string requirement;
        if (it->type == "WiiUGamePadViewport") requirement = "wiiu";
        else if (const auto found = it->properties.find("requires_platform"); found != it->properties.end())
            requirement = found->second;
        if (!requirement.empty() && requirement != platform) {
            removed += scene_subtree_size(*it);
            it = node.children.erase(it);
        } else {
            removed += filter_scene_children(*it, platform);
            ++it;
        }
    }
    return removed;
}
}

std::size_t filter_scene_for_platform(SceneDocument& scene, const std::string& platform) {
    if (platform.empty()) throw std::runtime_error("Scene export requires a target platform");
    if (scene.root.type == "WiiUGamePadViewport" ||
        (scene.root.properties.count("requires_platform") &&
         scene.root.properties.at("requires_platform") != platform))
        throw std::runtime_error("Scene root requires a different platform and cannot be omitted");
    const auto removed = filter_scene_children(scene.root, platform);
    scene.connections.erase(std::remove_if(scene.connections.begin(), scene.connections.end(),
        [&scene](const SceneSignalConnection& connection) {
            return !resolve_scene_node(scene.root, connection.source_path) ||
                   !resolve_scene_node(scene.root, connection.target_path);
        }), scene.connections.end());
    return removed;
}

void initialize_project(const fs::path& input_root, const ProjectMetadata& metadata) {
    const auto root = fs::absolute(input_root);
    if (!fs::is_directory(root)) throw std::runtime_error("Project root is not a directory: " + root.string());
    if (fs::directory_iterator(root) != fs::directory_iterator{})
        throw std::runtime_error("Project initialization requires an empty directory: " + root.string());
    (void)to_json(metadata);

    const auto cmake =
        "cmake_minimum_required(VERSION 3.21)\n"
        "project(ProteusProject LANGUAGES CXX)\n\n"
        "if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.24 AND CMAKE_CXX_COMPILER_ID MATCHES \"GNU|Clang\")\n"
        "  set(CMAKE_CXX_LINK_GROUP_USING_RESCAN_SUPPORTED TRUE)\n"
        "  set(CMAKE_CXX_LINK_GROUP_USING_RESCAN \"LINKER:--start-group\" \"LINKER:--end-group\")\n"
        "endif()\n"
        "find_package(ProteusEngine CONFIG REQUIRED)\n"
        "if(NOT TARGET Proteus::proteus-sdl2 OR NOT TARGET SDL2::SDL2)\n"
        "  message(FATAL_ERROR \"This project template requires the Engine SDL2 support package\")\n"
        "endif()\n"
        "if(NOT SDL2_TARGET)\n"
        "  set(SDL2_TARGET SDL2::SDL2)\n"
        "endif()\n"
        "add_executable(proteus_app src/main.cpp)\n"
        "target_compile_features(proteus_app PRIVATE cxx_std_17)\n"
        "if(TARGET SDL2::SDL2main)\n"
        "  target_link_libraries(proteus_app PRIVATE SDL2::SDL2main)\n"
        "endif()\n"
        "if(PROTEUS_PLATFORM STREQUAL \"wiiu\")\n"
        "  if(COMMAND wut_create_rpx)\n"
        "    wut_create_rpx(proteus_app)\n"
        "  endif()\n"
        "endif()\n"
        "target_link_libraries(proteus_app PRIVATE Proteus::proteus-engine Proteus::proteus-sdl2 ${SDL2_TARGET})\n"
        "if(TARGET Proteus::proteus-sdl2-image)\n"
        "  target_link_libraries(proteus_app PRIVATE Proteus::proteus-sdl2-image)\n"
        "  target_compile_definitions(proteus_app PRIVATE PROTEUS_SAMPLE_HAS_IMAGE=1)\n"
        "endif()\n"
        "if(TARGET Proteus::proteus-sdl2-ttf)\n"
        "  target_link_libraries(proteus_app PRIVATE Proteus::proteus-sdl2-ttf)\n"
        "  target_compile_definitions(proteus_app PRIVATE PROTEUS_SAMPLE_HAS_TTF=1)\n"
        "endif()\n"
        "if(TARGET Proteus::proteus-scene-json AND TARGET Proteus::proteus-ui-sdl2 AND\n"
        "   TARGET Proteus::proteus-sdl2-image AND TARGET Proteus::proteus-sdl2-ttf)\n"
        "  target_link_libraries(proteus_app PRIVATE Proteus::proteus-scene-json Proteus::proteus-ui-sdl2)\n"
        "  target_compile_definitions(proteus_app PRIVATE PROTEUS_SAMPLE_HAS_RUNTIME_SCENE=1)\n"
        "else()\n"
        "  target_compile_definitions(proteus_app PRIVATE PROTEUS_SAMPLE_HAS_RUNTIME_SCENE=0)\n"
        "  message(STATUS \"Proteus scene rendering is unavailable; building the SDL asset fallback\")\n"
        "endif()\n"
        "if(TARGET Proteus::proteus-physics3d-scene AND TARGET Proteus::proteus-scene-json AND TARGET Proteus::proteus-ui-sdl2)\n"
        "  target_link_libraries(proteus_app PRIVATE Proteus::proteus-physics3d-scene)\n"
        "  target_compile_definitions(proteus_app PRIVATE PROTEUS_SAMPLE_HAS_PHYSICS3D=1)\n"
        "else()\n"
        "  target_compile_definitions(proteus_app PRIVATE PROTEUS_SAMPLE_HAS_PHYSICS3D=0)\n"
        "endif()\n"
        "if(TARGET Proteus::proteus-physics2d-scene AND TARGET Proteus::proteus-scene-json AND TARGET Proteus::proteus-ui-sdl2)\n"
        "  target_link_libraries(proteus_app PRIVATE Proteus::proteus-physics2d-scene)\n"
        "  target_compile_definitions(proteus_app PRIVATE PROTEUS_SAMPLE_HAS_PHYSICS2D=1)\n"
        "else()\n"
        "  target_compile_definitions(proteus_app PRIVATE PROTEUS_SAMPLE_HAS_PHYSICS2D=0)\n"
        "endif()\n"
        "if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.24 AND TARGET SDL2_mixer::SDL2_mixer-static AND TARGET SDL2::SDL2-static)\n"
        "  target_link_libraries(proteus_app PRIVATE \"$<LINK_GROUP:RESCAN,SDL2_mixer::SDL2_mixer-static,SDL2::SDL2-static>\")\n"
        "endif()\n"
        "add_custom_command(TARGET proteus_app POST_BUILD\n"
        "  COMMAND \"${CMAKE_COMMAND}\" -E copy_directory \"${CMAKE_CURRENT_SOURCE_DIR}/assets\" \"$<TARGET_FILE_DIR:proteus_app>/assets\"\n"
        "  COMMAND \"${CMAKE_COMMAND}\" -E copy_directory \"${CMAKE_CURRENT_SOURCE_DIR}/scenes\" \"$<TARGET_FILE_DIR:proteus_app>/scenes\")\n"
        "install(TARGETS proteus_app RUNTIME DESTINATION bin)\n"
        "install(DIRECTORY assets/ DESTINATION bin/assets)\n"
        "install(DIRECTORY scenes/ DESTINATION bin/scenes)\n";
    const auto main_source =
        "#include <SDL.h>\n"
        "#include <proteus/core.h>\n"
        "#include <proteus/sdl2.h>\n"
        "#ifdef PROTEUS_SAMPLE_HAS_IMAGE\n#include <proteus/image.h>\n#endif\n"
        "#ifdef PROTEUS_SAMPLE_HAS_TTF\n#include <proteus/ttf.h>\n#endif\n"
        "#if PROTEUS_SAMPLE_HAS_RUNTIME_SCENE\n#include <proteus/scene_json.hpp>\n#include <proteus/ui_sdl2.hpp>\n#endif\n"
        "#if PROTEUS_SAMPLE_HAS_PHYSICS3D && PROTEUS_SAMPLE_HAS_RUNTIME_SCENE\n#include <proteus/scene_physics3d.hpp>\n#endif\n"
        "#if PROTEUS_SAMPLE_HAS_PHYSICS2D && PROTEUS_SAMPLE_HAS_RUNTIME_SCENE\n#include <proteus/scene_physics2d.hpp>\n#endif\n"
        "#include <cstdio>\n#include <cstdlib>\n#include <cstring>\n#include <string>\n\n"
        "#if PROTEUS_SAMPLE_HAS_RUNTIME_SCENE\n#include <memory>\n#include <utility>\n#include <vector>\n\n"
        "static std::unique_ptr<proteus::Node> load_start_scene(const std::string &base, std::string &error) {\n"
        "    const std::string path = base + \"scenes/main.scene.json\";\n"
        "    SDL_RWops *input = SDL_RWFromFile(path.c_str(), \"rb\");\n"
        "    if (!input) { error = std::string(\"Cannot open main scene: \") + SDL_GetError(); return {}; }\n"
        "    const Sint64 length = SDL_RWsize(input);\n"
        "    if (length < 0 || length > 16 * 1024 * 1024) { SDL_RWclose(input); error = \"Main scene exceeds the 16 MiB limit\"; return {}; }\n"
        "    std::string json(static_cast<size_t>(length), '\\0'); size_t offset = 0;\n"
        "    while (offset < json.size()) { const size_t count = SDL_RWread(input, &json[offset], 1, json.size() - offset); if (!count) { SDL_RWclose(input); error = \"Could not read main scene\"; return {}; } offset += count; }\n"
        "    if (SDL_RWclose(input) != 0) { error = \"Could not close main scene\"; return {}; }\n"
        "    return proteus::load_scene_json(json, error, base);\n}\n"
        "static proteus::AudioStreamPlayer *find_autoplay(proteus::Node &node) {\n"
        "    if (auto *audio = dynamic_cast<proteus::AudioStreamPlayer *>(&node); audio && audio->autoplay) return audio;\n"
        "    for (const auto &child : node.children()) if (auto *audio = find_autoplay(*child)) return audio; return nullptr;\n}\n#endif\n\n"
        "#if PROTEUS_SAMPLE_HAS_RUNTIME_SCENE\n"
        "static proteus::Button *find_button(proteus::Node &node, const char *name) {\n"
        "    if (node.name == name) if (auto *button = dynamic_cast<proteus::Button *>(&node)) return button;\n"
        "    for (const auto &child : node.children()) if (auto *button = find_button(*child, name)) return button; return nullptr;\n}\n"
        "static ProteusInputEvent scene_input_event(const SDL_Event &source) { ProteusInputEvent event{}; proteus_sdl2_translate_event(&source, &event); return event; }\n"
        "#endif\n\n"
        "static std::string sample_asset(const char *name) { char *base = SDL_GetBasePath(); std::string path = base ? base : \"\"; SDL_free(base); return path + \"assets/\" + name; }\n\n"
        "int main(int argc, char **argv) {\n"
        "    int frame_limit = argc == 3 && std::strcmp(argv[1], \"--frames\") == 0 ? std::atoi(argv[2]) : 0;\n"
        "    int sample_failed = 0;\n"
        "    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {\n"
        "        std::fprintf(stderr, \"SDL_Init: %s\\n\", SDL_GetError()); return 1;\n"
        "    }\n"
        "    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0) std::fprintf(stderr, \"Controller input unavailable: %s\\n\", SDL_GetError());\n"
        "    SDL_Window *window = SDL_CreateWindow(\"Proteus Engine Project\",\n"
        "        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 540, SDL_WINDOW_SHOWN);\n"
        "    if (!window) { std::fprintf(stderr, \"SDL_CreateWindow: %s\\n\", SDL_GetError()); SDL_Quit(); return 1; }\n"
        "    SDL_Renderer *renderer = static_cast<SDL_Renderer *>(proteus_sdl2_create_renderer(window));\n"
        "    if (!renderer) { std::fprintf(stderr, \"Renderer: %s\\n\", SDL_GetError()); SDL_DestroyWindow(window); SDL_Quit(); return 1; }\n"
        "    std::printf(\"Proteus Engine %s | %s\\n\", proteus_version(), SDL_GetPlatform());\n"
        "    bool running = true; int frame = 0; SDL_Event event;\n"
        "#if PROTEUS_SAMPLE_HAS_RUNTIME_SCENE\n"
        "    char *base_raw = SDL_GetBasePath(); const std::string base = base_raw ? base_raw : \"\"; SDL_free(base_raw);\n"
        "    std::string scene_error; auto scene = load_start_scene(base, scene_error);\n"
        "    if (!scene) { std::fprintf(stderr, \"Main scene load failed: %s\\n\", scene_error.c_str()); sample_failed = 1; }\n"
        "    else std::printf(\"Loaded main scene: %s\\n\", scene->name.c_str());\n"
        "    auto scene_renderer = std::make_unique<proteus::Sdl2UiRenderer>(renderer);\n"
        "    auto start_button = scene ? find_button(*scene, \"Start\") : nullptr;\n"
        "    auto exit_button = scene ? find_button(*scene, \"Exit\") : nullptr;\n"
        "    if (scene) { if (start_button) start_button->pressed = []() { std::printf(\"Start selected\\n\"); }; if (exit_button) exit_button->pressed = [&running]() { running = false; }; }\n"
        "    auto scene_tree = scene ? std::make_unique<proteus::SceneTree>(std::move(scene)) : nullptr;\n"
        "#if PROTEUS_SAMPLE_HAS_PHYSICS3D\n"
        "    auto physics_scene = scene_tree ? std::make_unique<proteus::physics::PhysicsScene3D>() : nullptr;\n"
        "#endif\n"
        "#if PROTEUS_SAMPLE_HAS_PHYSICS2D\n"
        "    auto physics_scene2d = scene_tree ? std::make_unique<proteus::physics::PhysicsScene2D>() : nullptr;\n"
        "#endif\n"
        "#if PROTEUS_SAMPLE_HAS_PHYSICS3D || PROTEUS_SAMPLE_HAS_PHYSICS2D\n"
        "    uint64_t physics_clock = proteus_time_monotonic_ns();\n"
        "#endif\n"
        "    if (scene_tree && !scene_renderer->set_font(sample_asset(\"fonts/DejaVuSans.ttf\"), 24, scene_error)) { std::fprintf(stderr, \"Scene font setup failed: %s\\n\", scene_error.c_str()); sample_failed = 1; }\n"
        "    if (scene_tree) if (auto *audio = find_autoplay(*scene_tree->root())) { if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) { std::fprintf(stderr, \"Scene audio initialization failed: %s\\n\", SDL_GetError()); sample_failed = 1; } else if (!audio->play(scene_error)) { std::fprintf(stderr, \"Scene audio failed: %s\\n\", scene_error.c_str()); sample_failed = 1; } else std::printf(\"Started scene audio: %s\\n\", audio->name.c_str()); }\n"
        "#endif\n"
        "#if PROTEUS_SAMPLE_HAS_IMAGE && !PROTEUS_SAMPLE_HAS_RUNTIME_SCENE\n"
        "    ProteusImage mascot{}; SDL_Texture *image_texture = nullptr;\n"
        "    if (proteus_image_load(sample_asset(\"images/mascot.png\").c_str(), &mascot) != 0) { std::fprintf(stderr, \"Sample PNG load failed: %s\\n\", proteus_image_error()); sample_failed = 1; }\n"
        "    else { image_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, mascot.width, mascot.height); if (!image_texture || SDL_UpdateTexture(image_texture, nullptr, mascot.rgba, mascot.width * 4) != 0) { std::fprintf(stderr, \"Sample PNG upload failed: %s\\n\", SDL_GetError()); sample_failed = 1; } }\n"
        "#endif\n"
        "#if PROTEUS_SAMPLE_HAS_TTF && !PROTEUS_SAMPLE_HAS_RUNTIME_SCENE\n"
        "    SDL_Texture *text_texture = nullptr; SDL_Rect text_rect{32, 320, 0, 0};\n"
        "    const std::string label = std::string(\"Proteus Engine \" ) + proteus_version() + \" | \" + SDL_GetPlatform(); ProteusImage text{};\n"
        "    if (proteus_ttf_open(sample_asset(\"fonts/DejaVuSans.ttf\").c_str(), 22) != 0) { std::fprintf(stderr, \"Sample font open failed: %s\\n\", proteus_ttf_error()); sample_failed = 1; }\n"
        "    else { if (proteus_ttf_render(label.c_str(), &text) != 0) { std::fprintf(stderr, \"Sample font render failed: %s\\n\", proteus_ttf_error()); sample_failed = 1; } else { text_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, text.width, text.height); if (!text_texture || SDL_UpdateTexture(text_texture, nullptr, text.rgba, text.width * 4) != 0) { std::fprintf(stderr, \"Sample font upload failed: %s\\n\", SDL_GetError()); sample_failed = 1; } else { text_rect.w = text.width; text_rect.h = text.height; } } proteus_image_free(&text); proteus_ttf_close(); }\n"
        "#endif\n"
        "    while (running) {\n"
        "        while (SDL_PollEvent(&event)) { if (event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)) running = false;\n"
        "#if PROTEUS_SAMPLE_HAS_RUNTIME_SCENE\n"
        "            if (scene_tree) { const ProteusInputEvent input = scene_input_event(event); if (input.type != PROTEUS_INPUT_NONE) { int width = 960, height = 540; SDL_GetRendererOutputSize(renderer, &width, &height); scene_tree->dispatch_input(input, proteus::make_vector2(static_cast<float>(width), static_cast<float>(height))); } }\n"
        "#endif\n"
        "        }\n"
        "#if PROTEUS_SAMPLE_HAS_PHYSICS3D || PROTEUS_SAMPLE_HAS_PHYSICS2D\n"
        "        if (scene_tree) { const uint64_t now = proteus_time_monotonic_ns(); const uint64_t elapsed = now >= physics_clock ? now - physics_clock : 0; physics_clock = now; float delta = static_cast<float>(elapsed) * 1.0e-9f; if (delta > 0.25f) delta = 0.25f; if (delta > 0.0f) {\n"
        "#if PROTEUS_SAMPLE_HAS_PHYSICS2D\n"
        "            if (physics_scene2d && !physics_scene2d->step(*scene_tree, delta, scene_error)) { std::fprintf(stderr, \"2D physics step failed: %s\\n\", scene_error.c_str()); sample_failed = 1; running = false; }\n"
        "#endif\n"
        "#if PROTEUS_SAMPLE_HAS_PHYSICS3D\n"
        "            if (physics_scene && !physics_scene->step(*scene_tree, delta, scene_error)) { std::fprintf(stderr, \"3D physics step failed: %s\\n\", scene_error.c_str()); sample_failed = 1; running = false; }\n"
        "#endif\n"
        "        } }\n"
        "#endif\n"
        "        SDL_SetRenderDrawColor(renderer, 18, 29, 52, 255); SDL_RenderClear(renderer);\n"
        "#if PROTEUS_SAMPLE_HAS_RUNTIME_SCENE\n"
        "        if (scene_tree && !scene_renderer->draw(*scene_tree->root(), scene_error)) { std::fprintf(stderr, \"Scene render failed: %s\\n\", scene_error.c_str()); sample_failed = 1; running = false; }\n"
        "#else\n"
        "#ifdef PROTEUS_SAMPLE_HAS_IMAGE\n        if (image_texture) { SDL_Rect dst{32, 32, 256, 256}; SDL_RenderCopy(renderer, image_texture, nullptr, &dst); }\n#endif\n"
        "#ifdef PROTEUS_SAMPLE_HAS_TTF\n        if (text_texture) SDL_RenderCopy(renderer, text_texture, nullptr, &text_rect);\n#endif\n"
        "#endif\n"
        "        SDL_RenderPresent(renderer); SDL_Delay(16); if (frame_limit > 0 && ++frame >= frame_limit) running = false;\n"
        "    }\n"
        "#if PROTEUS_SAMPLE_HAS_TTF && !PROTEUS_SAMPLE_HAS_RUNTIME_SCENE\n    if (text_texture) SDL_DestroyTexture(text_texture);\n#endif\n"
        "#if PROTEUS_SAMPLE_HAS_IMAGE && !PROTEUS_SAMPLE_HAS_RUNTIME_SCENE\n    if (image_texture) SDL_DestroyTexture(image_texture); proteus_image_free(&mascot);\n#endif\n"
        "#if PROTEUS_SAMPLE_HAS_RUNTIME_SCENE\n    proteus::stop_audio_stream(); scene_renderer.reset();\n#endif\n"
        "    SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit();\n"
        "    return sample_failed ? 1 : 0;\n"
        "}\n";
    SceneDocument starterScene;
    starterScene.root.type = "Control";
    starterScene.root.name = metadata.title;
    starterScene.root.properties["size"] = "640,480";
    starterScene.root.children.push_back(SceneNode{"TextureRect", "Mascot", {},
        {{"texture", "assets/images/mascot.png"}, {"position", "250,24"},
         {"size", "140,140"}, {"aspect_mode", "centered"}}});
    starterScene.root.children.push_back(SceneNode{"AudioStreamPlayer", "Sample Music", {},
        {{"stream", "assets/audio/sound.wav"}, {"autoplay", "true"}}});
    starterScene.root.children.push_back(SceneNode{"Label", "Platform and Engine", {},
        {{"text", "Proteus Engine"}, {"position", "220,174"}, {"size", "200,32"}}});
    starterScene.root.children.push_back(SceneNode{"Button", "Start", {},
        {{"text", "Start"}, {"position", "220,224"}, {"size", "200,48"}}});
    starterScene.root.children.push_back(SceneNode{"Button", "Exit", {},
        {{"text", "Exit"}, {"position", "220,284"}, {"size", "200,48"}}});

    std::vector<fs::path> created;
    try {
        fs::create_directories(root / "src");
        fs::create_directories(root / "assets");
        fs::create_directories(root / "scenes");
        const fs::path sample_assets = proteus_data_dir() / "templates" / "proteus-game-testbed" / "assets";
        if (!fs::is_directory(sample_assets))
            throw std::runtime_error("Proteus sample asset directory is missing: " + sample_assets.string());
        for (const auto& entry : fs::directory_iterator(sample_assets))
            fs::copy(entry.path(), root / "assets" / entry.path().filename(),
                     fs::copy_options::recursive);
        {
            std::ofstream output(root / "CMakeLists.txt");
            output << cmake;
            if (!output) throw std::runtime_error("Could not write CMakeLists.txt");
        }
        created.push_back(root / "CMakeLists.txt");
        {
            std::ofstream output(root / "src" / "main.cpp");
            output << main_source;
            if (!output) throw std::runtime_error("Could not write src/main.cpp");
        }
        created.push_back(root / "src" / "main.cpp");
        save_scene_document(root, metadata.main_scene, starterScene);
        created.push_back(root / fs::path(metadata.main_scene));
        save_project_metadata(root, metadata);
        created.push_back(project_file(root));
    } catch (...) {
        std::error_code ignored;
        for (const auto& path : created) fs::remove(path, ignored);
        fs::remove_all(root / "src", ignored);
        fs::remove_all(root / "assets", ignored);
        fs::remove_all(root / "scenes", ignored);
        throw;
    }
}

}
