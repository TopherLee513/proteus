#include "host.hpp"
#include "content_hash.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cctype>
#include <functional>
#include <map>
namespace proteus::host {
namespace {
std::string text_field(const nlohmann::json& value, const char* key) {
  if (!value.contains(key) || value.at(key).is_null()) return {};
  if (!value.at(key).is_string()) throw std::runtime_error(std::string(key) + " must be a string");
  return value.at(key).get<std::string>();
}
std::vector<PortlibDependency> dependencies_from(const nlohmann::json& value, const std::string& owner) {
  if (!value.is_array()) throw std::runtime_error(owner + " dependencies must be an array");
  std::vector<PortlibDependency> result;
  for (const auto& dependency : value) {
    if (!dependency.is_object()) throw std::runtime_error(owner + " dependency must be an object");
    PortlibDependency parsed;
    parsed.id = text_field(dependency, "id");
    parsed.scope = text_field(dependency, "scope");
    if (parsed.id.empty()) throw std::runtime_error(owner + " dependency is missing id");
    if (parsed.scope != "host" && parsed.scope != "target")
      throw std::runtime_error(owner + " dependency scope must be host or target");
    result.push_back(std::move(parsed));
  }
  return result;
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
  if (value.contains("cmake_options")) {
    if (!value.at("cmake_options").is_array())
      throw std::runtime_error("repository location cmake_options must be an array");
    for (const auto& option : value.at("cmake_options")) {
      if (!option.is_string())
        throw std::runtime_error("repository CMake options must be strings");
      const std::string argument = option.get<std::string>();
      const auto equals = argument.find('=');
      if (argument.rfind("-D", 0) != 0 || equals == std::string::npos || equals < 3 ||
          argument.find_first_of("\r\n") != std::string::npos || argument.find('\0') != std::string::npos ||
          argument.rfind("-DCMAKE_", 0) == 0 || argument.rfind("-DPROTEUS_", 0) == 0)
        throw std::runtime_error("repository CMake option must be a non-reserved -DNAME=value argument");
      location.cmake_options.push_back(argument);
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
    if (item.contains("dependencies"))
      repo.dependencies = dependencies_from(item.at("dependencies"), repo.id);
    if (item.contains("ports")) {
      if (!item.at("ports").is_array()) throw std::runtime_error(repo.id + " ports must be an array");
      for (const nlohmann::json& port : item.at("ports")) {
        PortlibPort entry;
        entry.platform = text_field(port, "platform");
        entry.mode = text_field(port, "mode");
        if (entry.mode.empty()) entry.mode = "source";
        if (entry.mode != "source" && entry.mode != "sdk-package" && entry.mode != "investigation")
          throw std::runtime_error(repo.id + " port mode must be source, sdk-package, or investigation");
        entry.probe_root = text_field(port, "probe_root");
        const fs::path probe_root(entry.probe_root);
        if (!entry.probe_root.empty() && (probe_root.is_absolute() || probe_root.has_root_name() ||
            std::any_of(probe_root.begin(), probe_root.end(), [](const fs::path& part) { return part == ".."; })))
          throw std::runtime_error(repo.id + " probe_root must remain inside the SDK root");
        if (port.contains("required_files")) {
          if (!port.at("required_files").is_array()) throw std::runtime_error(repo.id + " required_files must be an array");
          for (const auto& file : port.at("required_files")) {
            if (!file.is_string() || file.get<std::string>().empty())
              throw std::runtime_error(repo.id + " required_files entries must be nonempty strings");
            const fs::path relative(file.get<std::string>());
            if (relative.is_absolute() || relative.has_root_name() ||
                std::any_of(relative.begin(), relative.end(), [](const fs::path& part) { return part == ".."; }))
              throw std::runtime_error(repo.id + " required_files entries must remain inside the SDK root");
            entry.required_files.push_back(file.get<std::string>());
          }
        }
        if (entry.platform.empty()) throw std::runtime_error(repo.id + " port is missing platform");
        entry.source = location_from(port);
        if (port.contains("dependencies"))
          entry.dependencies = dependencies_from(port.at("dependencies"), repo.id + " port " + entry.platform);
        repo.ports.push_back(std::move(entry));
      }
    }
    repos.push_back(std::move(repo));
  }
  return repos;
}

std::vector<PortlibPlanItem> resolve_portlib_plan(const std::vector<PortlibRepo>& repos,
    const std::vector<std::string>& requested, const std::string& platform,
    const std::string& abi, const std::string& toolchain, const std::string& profile,
    const std::string& mode, const std::string& revision) {
  if (requested.empty()) throw std::runtime_error("portlib plan needs at least one requested package");
  if (!revision.empty() && requested.size() != 1)
    throw std::runtime_error("a recipe revision selector requires exactly one requested package");
  if (platform.empty() || abi.empty() || toolchain.empty() || profile.empty())
    throw std::runtime_error("portlib plan needs platform, ABI, toolchain identity, and profile");
  if (mode != "preferred" && mode != "source" && mode != "sdk-package")
    throw std::runtime_error("portlib plan mode must be preferred, source, or sdk-package");
  std::string normalized_profile = profile;
  std::transform(normalized_profile.begin(), normalized_profile.end(), normalized_profile.begin(),
      [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
  if (normalized_profile != "debug" && normalized_profile != "release" &&
      normalized_profile != "relwithdebinfo" && normalized_profile != "minsizerel")
    throw std::runtime_error("unsupported portlib build profile: " + profile);

  std::map<std::string, const PortlibRepo*> by_id;
  for (const auto& repo : repos) {
    if (!by_id.emplace(repo.id, &repo).second)
      throw std::runtime_error("duplicate portlib recipe id: " + repo.id);
  }

  std::vector<PortlibPlanItem> result;
  std::map<std::string, int> state;
  std::map<std::string, std::string> cache_keys;
  std::vector<std::string> stack;
  auto append_key_field = [](std::string& key, const std::string& name, const std::string& value) {
    key += name + "=" + std::to_string(value.size()) + ":" + value + "\n";
  };
  std::function<void(const std::string&, const std::string&)> visit;
  visit = [&](const std::string& id, const std::string& scope) {
    const std::string node = scope + ":" + id;
    const auto current = state.find(node);
    if (current != state.end() && current->second == 2) return;
    if (current != state.end() && current->second == 1) {
      std::string path;
      for (const auto& entry : stack) path += (path.empty() ? "" : " -> ") + entry;
      path += " -> " + node;
      throw std::runtime_error("portlib dependency cycle: " + path);
    }
    const auto found = by_id.find(id);
    if (found == by_id.end()) throw std::runtime_error("unknown portlib dependency: " + id);
    const PortlibRepo& repo = *found->second;
    std::vector<const PortlibPort*> candidates;
    for (const auto& port : repo.ports) {
      if ((scope == "host" && port.platform == "host") ||
          (scope == "target" && port.platform == platform)) {
        if (stack.empty() && !revision.empty() && port.source.revision != revision) continue;
        if (port.mode != "investigation" && (mode == "preferred" || port.mode == mode))
          candidates.push_back(&port);
      }
    }
    const PortlibPort* selected_port = nullptr;
    if (!candidates.empty()) {
      if (mode == "preferred") {
        std::sort(candidates.begin(), candidates.end(), [](const PortlibPort* left, const PortlibPort* right) {
          return (left->mode == "sdk-package") > (right->mode == "sdk-package");
        });
      }
      selected_port = candidates.front();
      if (candidates.size() > 1 && candidates[0]->mode == candidates[1]->mode)
        throw std::runtime_error("ambiguous " + candidates[0]->mode + " recipes for " + id + " on " + platform);
    }
    if (!selected_port && !repo.ports.empty())
      throw std::runtime_error("no " + scope + " recipe for " + id + " on " + (scope == "host" ? "host" : platform));
    if (!selected_port && scope == "target")
      throw std::runtime_error("no target recipe for " + id + " on " + platform);

    state[node] = 1;
    stack.push_back(node);
    for (const auto& dependency : repo.dependencies) visit(dependency.id, dependency.scope);
    if (selected_port)
      for (const auto& dependency : selected_port->dependencies) visit(dependency.id, dependency.scope);

    const RepoLocation& source = selected_port ? selected_port->source : repo.upstream;
    const std::string node_platform = scope == "host" ? "host" : platform;
    std::string cache_key = "proteus-portlib-input-v1\n";
    append_key_field(cache_key, "id", id);
    append_key_field(cache_key, "scope", scope);
    append_key_field(cache_key, "mode", selected_port ? selected_port->mode : mode);
    append_key_field(cache_key, "platform", node_platform);
    append_key_field(cache_key, "abi", scope == "host" ? "host" : abi);
    append_key_field(cache_key, "toolchain", scope == "host" ? "host" : toolchain);
    append_key_field(cache_key, "profile", normalized_profile);
    append_key_field(cache_key, "kind", source.kind);
    append_key_field(cache_key, "url", source.url);
    append_key_field(cache_key, "revision", source.revision);
    append_key_field(cache_key, "path", source.path);
    append_key_field(cache_key, "sha256", source.sha256);
    append_key_field(cache_key, "package", source.package);
    for (const auto& option : source.cmake_options)
      append_key_field(cache_key, "cmake_option", option);
    for (const auto& patch : source.patches) {
      append_key_field(cache_key, "patch", patch);
      const fs::path patch_file = fs::canonical(proteus_data_dir() / patch);
      const fs::path relative_patch = fs::relative(patch_file, fs::canonical(proteus_data_dir()));
      if (relative_patch.empty() || relative_patch.is_absolute() || *relative_patch.begin() == "..")
        throw std::runtime_error("portlib patch escapes Proteus data directory: " + patch);
      append_key_field(cache_key, "patch_sha256", file_sha256(patch_file));
    }
    for (const auto& dependency : repo.dependencies)
      append_key_field(cache_key, "dependency:" + dependency.scope + ":" + dependency.id,
          cache_keys.at(dependency.scope + ":" + dependency.id));
    if (selected_port) {
      for (const auto& dependency : selected_port->dependencies)
        append_key_field(cache_key, "dependency:" + dependency.scope + ":" + dependency.id,
            cache_keys.at(dependency.scope + ":" + dependency.id));
    }

    cache_keys[node] = cache_key;
    result.push_back({id, node_platform, scope, selected_port ? selected_port->mode : mode,
        source.package, source, std::move(cache_key)});
    stack.pop_back();
    state[node] = 2;
  };
  for (const auto& id : requested) visit(id, "target");
  return result;
}
}
