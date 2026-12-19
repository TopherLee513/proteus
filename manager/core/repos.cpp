#include "host.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cctype>
namespace proteus::host {
namespace {
std::string text_field(const nlohmann::json& value, const char* key) {
  if (!value.contains(key) || value.at(key).is_null()) return {};
  if (!value.at(key).is_string()) throw std::runtime_error(std::string(key) + " must be a string");
  return value.at(key).get<std::string>();
}
RepoLocation location_from(const nlohmann::json& value) {
  if (!value.is_object()) throw std::runtime_error("repository location must be an object");
  RepoLocation location;
  location.role = text_field(value, "role");
  location.kind = text_field(value, "kind");
  location.provider = text_field(value, "provider");
  location.url = text_field(value, "url");
  location.revision = text_field(value, "revision");
  location.path = text_field(value, "path");
  location.package = text_field(value, "package");
  location.sha256 = text_field(value, "sha256");
  location.compatibility = text_field(value, "compatibility");
  if (!location.sha256.empty()) {
    if (location.sha256.size() != 64 ||
        !std::all_of(location.sha256.begin(), location.sha256.end(), [](unsigned char ch) { return std::isxdigit(ch) != 0; })) {
      throw std::runtime_error("repository location sha256 must contain 64 hexadecimal characters");
    }
  }
  if (value.contains("patches")) {
    if (!value.at("patches").is_array()) throw std::runtime_error("repository location patches must be an array");
    for (const auto& patch : value.at("patches")) {
      if (!patch.is_string()) throw std::runtime_error("repository patch path must be a string");
      const std::string patch_name = patch.get<std::string>();
      const fs::path patch_path(patch_name);
      if (patch_name.empty() || patch_name.find('\\') != std::string::npos ||
          patch_name.find(':') != std::string::npos || patch_path.is_absolute() || patch_path.has_root_name()) {
        throw std::runtime_error("repository patch path must be a relative POSIX path");
      }
      for (const auto& component : patch_path) {
        if (component == "..") throw std::runtime_error("repository patch path cannot escape the repository");
      }
      location.patches.push_back(patch_name);
    }
  }
  if (location.url.empty()) throw std::runtime_error("repository location is missing url");
  if (location.kind.empty()) location.kind = "git";
  return location;
}
}
fs::path portlib_manifest_path() {
  if (const char* override_path = std::getenv("PROTEUS_PORTLIB_MANIFEST")) {
    if (*override_path) return expand_path(override_path);
  }
  return proteus_data_dir() / "recipes" / "portlibs.json";
}
std::vector<PortlibRepo> load_portlib_repos(const fs::path& manifest) {
  std::ifstream input(manifest);
  if (!input) throw std::runtime_error("Cannot read portlib manifest: " + manifest.string());
  std::ostringstream buffer;
  buffer << input.rdbuf();
  nlohmann::json root;
  try {
    root = nlohmann::json::parse(buffer.str());
  } catch (const nlohmann::json::exception& error) {
    throw std::runtime_error(manifest.string() + ": " + error.what());
  }
  if (!root.is_object()) throw std::runtime_error("portlib manifest must be an object");
  if (root.value("version", 0) != 1) throw std::runtime_error("unsupported portlib manifest version");
  if (!root.contains("libraries") || !root.at("libraries").is_array()) throw std::runtime_error("portlib manifest is missing libraries");
  std::vector<PortlibRepo> repos;
  for (const nlohmann::json& item : root.at("libraries")) {
    if (!item.is_object()) throw std::runtime_error("library entry must be an object");
    PortlibRepo repo;
    repo.id = text_field(item, "id");
    repo.name = text_field(item, "name");
    repo.license = text_field(item, "license");
    repo.summary = text_field(item, "summary");
    if (repo.id.empty() || repo.name.empty()) throw std::runtime_error("library entry needs id and name");
    if (!item.contains("upstream")) throw std::runtime_error(repo.id + " is missing upstream");
    repo.upstream = location_from(item.at("upstream"));
    if (item.contains("ports")) {
      if (!item.at("ports").is_array()) throw std::runtime_error(repo.id + " ports must be an array");
      for (const nlohmann::json& port : item.at("ports")) {
        PortlibPort entry;
        entry.platform = text_field(port, "platform");
        if (entry.platform.empty()) throw std::runtime_error(repo.id + " port is missing platform");
        entry.source = location_from(port);
        repo.ports.push_back(std::move(entry));
      }
    }
    repos.push_back(std::move(repo));
  }
  return repos;
}
}
