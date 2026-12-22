#include "project_commands.hpp"

#include "host.hpp"
#include "project.hpp"

#include <json/json.h>

#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <utility>

namespace proteus::cli {
using namespace proteus::host;

int initialize_project_command(int argc, char** argv) {
    auto metadata = default_project_metadata(fs::current_path());
    for (int index = 2; index < argc; ++index) {
        const std::string option = argv[index];
        if (index + 1 >= argc) throw std::runtime_error("Missing value for " + option);
        const std::string value = argv[++index];
        if (option == "--title") metadata.title = value;
        else if (option == "--description") metadata.description = value;
        else if (option == "--version") metadata.version = value;
        else if (option == "--author") metadata.author = value;
        else if (option == "--license") metadata.license = value;
        else if (option == "--type") metadata.project_type = value;
        else throw std::runtime_error("Unknown initialization option: " + option);
    }
    const auto root = fs::current_path();
    initialize_project(root, metadata);
    std::cout << "Created Proteus project '" << metadata.title << "' in " << root << '\n'
              << "Manifest: " << (root / "proteus.project") << '\n'
              << "Build: proteus engine-project-build linux --name proteus-app --source \""
              << root.string() << "\"\n";
    return 0;
}

int resolve_features_command(int argc, char** argv) {
    fs::path project_root;
    std::string platform;
    bool json_output = false;
    for (int index = 3; index < argc; ++index) {
        const std::string option = argv[index];
        if (option == "--json") {
            json_output = true;
            continue;
        }
        if (index + 1 >= argc)
            throw std::runtime_error("Missing value for " + option);
        const std::string value = argv[++index];
        if (option == "--project") project_root = fs::absolute(expand_path(value)).lexically_normal();
        else if (option == "--platform") platform = value;
        else throw std::runtime_error("Unknown feature resolver option: " + option);
    }
    if (project_root.empty() || platform.empty() || !json_output)
        throw std::runtime_error(
            "Usage: proteus features resolve --project PATH --platform PLATFORM --json");

    const auto metadata = load_project_metadata(project_root);
    const auto scene = load_scene_document(project_root, metadata.main_scene);
    const auto cmake_path = project_root / "CMakeLists.txt";
    std::ifstream cmake_input(cmake_path);
    const bool cmake_present = static_cast<bool>(cmake_input);
    std::string cmake_text;
    if (cmake_present)
        cmake_text.assign(std::istreambuf_iterator<char>(cmake_input), std::istreambuf_iterator<char>());
    const auto features = inspect_project_features(scene, platform, cmake_text, false);

    Json::Value result(Json::objectValue);
    result["schema_version"] = 1;
    result["project"] = Json::Value(Json::objectValue);
    result["project"]["title"] = metadata.title;
    result["project"]["root"] = project_root.string();
    result["project"]["scene"] = metadata.main_scene;
    result["platform"] = platform;
    result["build_verified"] = false;
    result["cmake_present"] = cmake_present;
    result["features"] = Json::Value(Json::arrayValue);
    result["diagnostics"] = Json::Value(Json::arrayValue);
    if (!cmake_present)
        result["diagnostics"].append(
            "CMakeLists.txt is missing at the project root; all linked states are false.");
    for (const auto& feature : features) {
        Json::Value item(Json::objectValue);
        item["id"] = feature.id;
        item["label"] = feature.label;
        item["target"] = feature.target;
        item["required"] = feature.required;
        item["linked"] = feature.linked;
        item["verified"] = feature.verified;
        if (!feature.required) item["status"] = feature.target.empty() ? "not_required" : "unused";
        else if (feature.target.empty()) item["status"] = "unsupported";
        else if (!feature.linked) item["status"] = "missing";
        else item["status"] = "linked";
        result["features"].append(std::move(item));
    }
    std::cout << result.toStyledString();
    return 0;
}

Json::Value summarize_scene(const SceneDocument& scene) {
    Json::Value summary(Json::objectValue);
    summary["schema_version"] = scene.schema_version;
    summary["root"] = Json::Value(Json::objectValue);
    summary["root"]["type"] = scene.root.type;
    summary["root"]["name"] = scene.root.name;
    std::map<std::string, std::size_t> type_counts;
    std::size_t node_count = 0;
    auto visit = [&](auto&& self, const SceneNode& node) -> void {
        ++node_count;
        ++type_counts[node.type];
        for (const auto& child : node.children) self(self, child);
    };
    visit(visit, scene.root);
    summary["node_count"] = static_cast<Json::UInt64>(node_count);
    summary["node_types"] = Json::Value(Json::arrayValue);
    for (const auto& [type, count] : type_counts) {
        Json::Value item(Json::objectValue);
        item["type"] = type;
        item["count"] = static_cast<Json::UInt64>(count);
        summary["node_types"].append(std::move(item));
    }
    summary["connection_count"] = static_cast<Json::UInt64>(scene.connections.size());
    return summary;
}

int validate_scene_command(int argc, char** argv) {
    fs::path project_root;
    std::string requested_scene;
    bool json_output = false;
    for (int index = 3; index < argc; ++index) {
        const std::string option = argv[index];
        if (option == "--json") {
            json_output = true;
            continue;
        }
        if (index + 1 >= argc)
            throw std::runtime_error("Missing value for " + option);
        const std::string value = argv[++index];
        if (option == "--project") project_root = fs::absolute(expand_path(value)).lexically_normal();
        else if (option == "--scene") requested_scene = value;
        else throw std::runtime_error("Unknown scene validation option: " + option);
    }
    if (project_root.empty() || !json_output)
        throw std::runtime_error(
            "Usage: proteus scene validate --project PATH [--scene RELATIVE_PATH] --json");

    Json::Value result(Json::objectValue);
    result["schema_version"] = 1;
    result["valid"] = false;
    result["project_root"] = project_root.string();
    result["scene_path"] = requested_scene;
    result["diagnostics"] = Json::Value(Json::arrayValue);
    try {
        const auto metadata = load_project_metadata(project_root);
        if (requested_scene.empty()) requested_scene = metadata.main_scene;
        result["project_title"] = metadata.title;
        result["scene_path"] = requested_scene;
        const auto scene = load_scene_document(project_root, requested_scene);
        const auto summary = summarize_scene(scene);
        result["valid"] = true;
        result["scene_schema_version"] = summary["schema_version"];
        result["root"] = summary["root"];
        result["node_count"] = summary["node_count"];
        result["node_types"] = summary["node_types"];
        result["connection_count"] = summary["connection_count"];
    } catch (const std::exception& error) {
        Json::Value diagnostic(Json::objectValue);
        diagnostic["code"] = "project_or_scene_invalid";
        diagnostic["message"] = error.what();
        result["diagnostics"].append(std::move(diagnostic));
        std::cout << result.toStyledString();
        return 1;
    }
    std::cout << result.toStyledString();
    return 0;
}

int inspect_project_command(int argc, char** argv) {
    fs::path project_root;
    std::string platform;
    bool json_output = false;
    for (int index = 3; index < argc; ++index) {
        const std::string option = argv[index];
        if (option == "--json") {
            json_output = true;
            continue;
        }
        if (index + 1 >= argc)
            throw std::runtime_error("Missing value for " + option);
        const std::string value = argv[++index];
        if (option == "--project") project_root = fs::absolute(expand_path(value)).lexically_normal();
        else if (option == "--platform") platform = value;
        else throw std::runtime_error("Unknown project inspection option: " + option);
    }
    if (project_root.empty() || !json_output)
        throw std::runtime_error(
            "Usage: proteus project inspect --project PATH [--platform PLATFORM] --json");

    Json::Value result(Json::objectValue);
    result["schema_version"] = 1;
    result["valid"] = false;
    result["diagnostics"] = Json::Value(Json::arrayValue);
    try {
        const auto metadata = load_project_metadata(project_root);
        const auto scene = load_scene_document(project_root, metadata.main_scene);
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
        project["root"] = project_root.string();
        project["asset_roots"] = Json::Value(Json::arrayValue);
        for (const auto& root : metadata.asset_roots) project["asset_roots"].append(root);
        result["project"] = std::move(project);
        result["scene"] = summarize_scene(scene);
        result["scene"]["path"] = metadata.main_scene;

        const auto cmake_path = project_root / "CMakeLists.txt";
        std::ifstream cmake_input(cmake_path);
        const bool cmake_present = static_cast<bool>(cmake_input);
        result["cmake_present"] = cmake_present;
        if (!cmake_present)
            result["diagnostics"].append(
                "CMakeLists.txt is missing at the project root; direct link states will be false.");
        if (!platform.empty()) {
            std::string cmake_text;
            if (cmake_present)
                cmake_text.assign(std::istreambuf_iterator<char>(cmake_input), std::istreambuf_iterator<char>());
            result["platform"] = platform;
            result["build_verified"] = false;
            result["features"] = Json::Value(Json::arrayValue);
            for (const auto& feature : inspect_project_features(scene, platform, cmake_text, false)) {
                Json::Value item(Json::objectValue);
                item["id"] = feature.id;
                item["label"] = feature.label;
                item["target"] = feature.target;
                item["required"] = feature.required;
                item["linked"] = feature.linked;
                item["verified"] = feature.verified;
                item["status"] = !feature.required
                    ? (feature.target.empty() ? "not_required" : "unused")
                    : (feature.target.empty() ? "unsupported" : (feature.linked ? "linked" : "missing"));
                result["features"].append(std::move(item));
            }
        }
        result["valid"] = true;
    } catch (const std::exception& error) {
        Json::Value diagnostic(Json::objectValue);
        diagnostic["code"] = "project_inspection_failed";
        diagnostic["message"] = error.what();
        result["diagnostics"].append(std::move(diagnostic));
        std::cout << result.toStyledString();
        return 1;
    }
    std::cout << result.toStyledString();
    return 0;
}
}
