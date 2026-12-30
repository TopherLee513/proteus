#include "host.hpp"
#include "project_commands.hpp"

#include <json/json.h>

#include <iostream>
#include <stdexcept>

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
        "Engine SDL2 selection: --engine-option -DPROTEUS_SDL2_PROVIDER=auto|sdk|overlay\n"
        "  and optional --engine-option -DPROTEUS_SDL2_ROOT=/path/to/sdl2-prefix.\n"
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

}

int main(int argc, char** argv) {
    try {
        if (argc == 1 || (argc == 2 && (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h"))) {
            usage(std::cout);
            return argc == 1 ? 2 : 0;
        }
        if (std::string(argv[1]) == "--init") return proteus::cli::initialize_project_command(argc, argv);
        if (std::string(argv[1]) == "features") {
            if (argc < 3 || std::string(argv[2]) != "resolve")
                throw std::runtime_error(
                    "Usage: proteus features resolve --project PATH --platform PLATFORM --json");
            return proteus::cli::resolve_features_command(argc, argv);
        }
        if (std::string(argv[1]) == "scene") {
            if (argc < 3 || std::string(argv[2]) != "validate")
                throw std::runtime_error(
                    "Usage: proteus scene validate --project PATH [--scene RELATIVE_PATH] --json");
            return proteus::cli::validate_scene_command(argc, argv);
        }
        if (std::string(argv[1]) == "project") {
            if (argc < 3 || std::string(argv[2]) != "inspect")
                throw std::runtime_error(
                    "Usage: proteus project inspect --project PATH [--platform PLATFORM] --json");
            return proteus::cli::inspect_project_command(argc, argv);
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
