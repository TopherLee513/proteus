#include "host.hpp"

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <fstream>
#include <set>
#include <stdexcept>
#include <utility>

namespace proteus::host {

fs::path tool_manifest_path() {
    if (const char* override_path = std::getenv("PROTEUS_TOOL_MANIFEST")) {
        if (*override_path) return expand_path(override_path);
    }
    return proteus_data_dir() / "recipes" / "tool_manifest.json";
}

std::vector<ToolRecipe> load_tool_catalog(const fs::path& manifest) {
    std::ifstream input(manifest);
    if (!input) throw std::runtime_error("Cannot read tool manifest: " + manifest.string());

    nlohmann::json root;
    try {
        root = nlohmann::json::parse(input);
    } catch (const nlohmann::json::exception& error) {
        throw std::runtime_error(manifest.string() + ": " + error.what());
    }
    if (!root.is_object() || root.value("schema_version", 0) != 1 ||
        !root.contains("tools") || !root.at("tools").is_array()) {
        throw std::runtime_error("tool manifest must have schema_version 1 and a tools array");
    }

    std::vector<ToolRecipe> tools;
    std::set<std::string> ids;
    for (const auto& entry : root.at("tools")) {
        if (!entry.is_object()) throw std::runtime_error("tool manifest entries must be objects");
        ToolRecipe tool;
        const auto required_string = [&](const char* key) {
            if (!entry.contains(key) || !entry.at(key).is_string() || entry.at(key).get<std::string>().empty()) {
                throw std::runtime_error(std::string("tool manifest entry is missing string field '") + key + "'");
            }
            return entry.at(key).get<std::string>();
        };
        tool.id = required_string("id");
        tool.name = required_string("name");
        tool.role = required_string("role");
        tool.platform = required_string("platform");
        tool.url = required_string("url");
        tool.status = required_string("status");
        tool.install_method = required_string("install_method");
        if (!ids.insert(tool.id).second) throw std::runtime_error("duplicate tool id: " + tool.id);
        tool.version = entry.value("version", std::string{});
        tool.host = entry.value("host", std::string{});
        tool.sha256 = entry.value("sha256", std::string{});
        tool.notes = entry.value("notes", std::string{});
        tool.pre_release = entry.value("pre_release", false);
        tool.not_a_target_sdk = entry.value("not_a_target_sdk", false);
        if (!tool.sha256.empty() &&
            (tool.sha256.size() != 64 || tool.sha256.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos)) {
            throw std::runtime_error("tool manifest has invalid SHA-256 for " + tool.id);
        }
        tools.push_back(std::move(tool));
    }
    return tools;
}

} // namespace proteus::host
