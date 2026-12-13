#include "project.hpp"

#include <json/json.h>

#include <algorithm>
#include <fstream>
#include <regex>
#include <stdexcept>

namespace proteus::host {
namespace {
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

void validate(const ProjectMetadata& metadata) {
    if (metadata.schema_version != 1) throw std::runtime_error("Unsupported Proteus project schema version");
    if (metadata.title.empty()) throw std::runtime_error("Project title is required");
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
    return metadata;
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

void initialize_project(const fs::path& input_root, const ProjectMetadata& metadata) {
    const auto root = fs::absolute(input_root);
    if (!fs::is_directory(root)) throw std::runtime_error("Project root is not a directory: " + root.string());
    if (fs::directory_iterator(root) != fs::directory_iterator{})
        throw std::runtime_error("Project initialization requires an empty directory: " + root.string());
    (void)to_json(metadata);

    const auto cmake =
        "cmake_minimum_required(VERSION 3.21)\n"
        "project(ProteusProject LANGUAGES CXX)\n\n"
        "find_package(ProteusEngine CONFIG REQUIRED)\n"
        "add_executable(proteus_app src/main.cpp)\n"
        "target_compile_features(proteus_app PRIVATE cxx_std_17)\n"
        "target_link_libraries(proteus_app PRIVATE Proteus::proteus-engine)\n"
        "install(TARGETS proteus_app RUNTIME DESTINATION bin)\n";
    const auto main_source =
        "#include <proteus/core.h>\n"
        "#include <cstdio>\n\n"
        "int main() {\n"
        "    std::printf(\"Proteus Engine %s\\n\", proteus_version());\n"
        "    return 0;\n"
        "}\n";
    const auto scene =
        "{\n"
        "  \"schema_version\": 1,\n"
        "  \"root\": {\n"
        "    \"type\": \"Node\",\n"
        "    \"name\": \"Root\",\n"
        "    \"children\": []\n"
        "  }\n"
        "}\n";

    std::vector<fs::path> created;
    try {
        fs::create_directories(root / "src");
        fs::create_directories(root / "assets");
        fs::create_directories(root / "scenes");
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
        {
            std::ofstream output(root / "scenes" / "main.scene.json");
            output << scene;
            if (!output) throw std::runtime_error("Could not write scenes/main.scene.json");
        }
        created.push_back(root / "scenes" / "main.scene.json");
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
