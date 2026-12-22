#include "host.hpp"
#include "project.hpp"

#include <json/json.h>

#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <utility>

using namespace proteus::host;

namespace {
void usage(std::ostream& output) {
    output <<
        "Usage:\n"
        "  proteus --init [--title TEXT] [--description TEXT] [--version X.Y.Z]\n"
        "                 [--author TEXT] [--license SPDX] [--type game|application|library]\n"
        "  proteus ACTION PLATFORM [--sdk PATH --toolchain FILE --url URL --revision REF\n"
        "      --kind git|archive --sha256 HASH --env NAME=value --name NAME\n"
        "      --source PATH --config Release --option -DKEY=VALUE\n"
        "      --port-source CMAKE_SOURCE_DIR --port-revision REVISION\n"
        "      --engine-option -DKEY=VALUE --jobs N\n"
        "      --mode preferred|source|sdk-package (port-plan only)\n"
        "      --export-format homebrew --android-abi ABI --android-api API]\n\n"
        "Project initialization requires the current directory to be empty. It creates\n"
        "proteus.project, sample assets, and an SDL2 windowed CMake app linked to Proteus Engine.\n"
        "Build actions include configure, build, run (native Linux), install, clean, engine-build, and\n"
        "engine-project-build. Use 'proteus ACTION PLATFORM' for SDK and build services.\n"
        "Native development dependencies: engine-deps-plan linux, then engine-deps-install linux.\n"
        "Exports: export-homebrew, export-ps3-pkg, export-desktop, and export-android-apk.\n"
        "Android APK export currently builds the bundled sample template.\n"
        "Read-only catalogs: proteus tool-list [PLATFORM] [--json].\n"
        "Project feature report: proteus features resolve --project PATH --platform PLATFORM --json.\n"
        "Scene validation: proteus scene validate --project PATH [--scene RELATIVE_PATH] --json.\n"
        "Project inspection: proteus project inspect --project PATH [--platform PLATFORM] --json.\n"
        "Portlib commands: port-check PLATFORM --name PACKAGE [--sdk SDK_ROOT];\n"
        "  port-prepare PLATFORM --name PACKAGE --port-source UNPACKED_SOURCE [--port-revision REVISION];\n"
        "  port-build-cmake PLATFORM --name PACKAGE --port-source CMAKE_SOURCE_DIR [--port-revision REVISION];\n"
        "  port-promote PLATFORM --name PACKAGE [--config Release];\n"
        "  port-uninstall PLATFORM --name PACKAGE [--config Release];\n"
        "  port-plan PLATFORM --name PACKAGE [--mode preferred|source|sdk-package];\n"
        "  port-lock PLATFORM --name PACKAGE [--mode preferred|source|sdk-package] [--lockfile PATH];\n"
        "  port-lock-check PLATFORM --lockfile PATH.\n";
}

int initialize(int argc, char** argv) {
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

int resolve_features(int argc, char** argv) {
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

int validate_scene(int argc, char** argv) {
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

int inspect_project(int argc, char** argv) {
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

int main(int argc, char** argv) {
    try {
        if (argc == 1 || (argc == 2 && (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h"))) {
            usage(std::cout);
            return argc == 1 ? 2 : 0;
        }
        if (std::string(argv[1]) == "--init") return initialize(argc, argv);
        if (std::string(argv[1]) == "features") {
            if (argc < 3 || std::string(argv[2]) != "resolve")
                throw std::runtime_error(
                    "Usage: proteus features resolve --project PATH --platform PLATFORM --json");
            return resolve_features(argc, argv);
        }
        if (std::string(argv[1]) == "scene") {
            if (argc < 3 || std::string(argv[2]) != "validate")
                throw std::runtime_error(
                    "Usage: proteus scene validate --project PATH [--scene RELATIVE_PATH] --json");
            return validate_scene(argc, argv);
        }
        if (std::string(argv[1]) == "project") {
            if (argc < 3 || std::string(argv[2]) != "inspect")
                throw std::runtime_error(
                    "Usage: proteus project inspect --project PATH [--platform PLATFORM] --json");
            return inspect_project(argc, argv);
        }
        if (std::string(argv[1]) == "tool-list") {
            bool json_output = false;
            std::string platform;
            for (int index = 2; index < argc; ++index) {
                const std::string argument = argv[index];
                if (argument == "--json") json_output = true;
                else if (!argument.empty() && argument.front() == '-') {
                    throw std::runtime_error("Usage: proteus tool-list [PLATFORM] [--json]");
                } else if (platform.empty()) platform = argument;
                else throw std::runtime_error("Usage: proteus tool-list [PLATFORM] [--json]");
            }
            Json::Value result(Json::objectValue);
            result["schema_version"] = 1;
            result["tools"] = Json::Value(Json::arrayValue);
            for (const auto& tool : load_tool_catalog(tool_manifest_path())) {
                if (!platform.empty() && tool.platform != platform) continue;
                if (json_output) {
                    Json::Value entry(Json::objectValue);
                    entry["id"] = tool.id;
                    entry["name"] = tool.name;
                    entry["role"] = tool.role;
                    entry["platform"] = tool.platform;
                    entry["version"] = tool.version;
                    entry["host"] = tool.host;
                    entry["url"] = tool.url;
                    entry["sha256"] = tool.sha256;
                    entry["status"] = tool.status;
                    entry["install_method"] = tool.install_method;
                    entry["pre_release"] = tool.pre_release;
                    entry["not_a_target_sdk"] = tool.not_a_target_sdk;
                    entry["notes"] = tool.notes;
                    result["tools"].append(std::move(entry));
                } else {
                    std::cout << tool.id << " | " << tool.name << " | " << tool.role << " | "
                              << tool.platform << " | " << (tool.version.empty() ? "unversioned" : tool.version)
                              << " | " << tool.status;
                    if (tool.pre_release) std::cout << " | pre-release";
                    if (!tool.sha256.empty()) std::cout << " | sha256:" << tool.sha256;
                    std::cout << "\n  " << tool.url << "\n";
                }
            }
            if (json_output) std::cout << result.toStyledString();
            return 0;
        }
        if (argc < 3) {
            usage(std::cerr);
            return 2;
        }

        Workspace workspace;
        auto profile = workspace.load(argv[2]);
        Project project;
        for (int index = 3; index < argc; index += 2) {
            if (index + 1 >= argc) throw std::runtime_error("Missing value for " + std::string(argv[index]));
            const std::string key = argv[index];
            const std::string value = argv[index + 1];
            if (key == "--sdk") { profile.sdk = value; profile.toolchain.clear(); }
            else if (key == "--toolchain") profile.toolchain = value;
            else if (key == "--url") profile.url = value;
            else if (key == "--revision") profile.revision = value;
            else if (key == "--kind") profile.kind = value;
            else if (key == "--sha256") profile.sha256 = value;
            else if (key == "--env") profile.environment += value + "\n";
            else if (key == "--name") project.name = value;
            else if (key == "--source") project.source = value;
            else if (key == "--port-source") project.port_source = value;
            else if (key == "--port-revision") project.port_revision = value;
            else if (key == "--config") project.config = value;
            else if (key == "--option") project.options += value + "\n";
            else if (key == "--engine-option") project.engine_options += value + "\n";
            else if (key == "--jobs") project.jobs = std::stoi(value);
            else if (key == "--android-abi") project.android_abi = value;
            else if (key == "--android-api") project.android_api = std::stoi(value);
            else if (key == "--export-format") project.export_format = value;
            else if (key == "--mode") project.port_mode = value;
            else if (key == "--lockfile") project.lockfile = value;
            else throw std::runtime_error("Unknown option " + key);
        }
        const std::string action = argv[1];
        if (action == "save") {
            workspace.save(workspace.discover(profile));
            return 0;
        }
        return workspace.execute(action, profile, project,
            [](const std::string& text) { std::cout << text << std::flush; });
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
