#include "host.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <set>
#include <stdexcept>

namespace proteus::host {
namespace {
std::string normalize_config(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}
bool valid_package_id(const std::string& name) {
    return !name.empty() && name != "sample" && name != "." && name != ".." &&
        name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-") == std::string::npos;
}
std::vector<fs::path> read_owned_paths(const fs::path& manifest,
                                       const std::string& expected_name,
                                       const std::string& expected_config) {
    std::ifstream input(manifest);
    std::string name, config;
    if (!(input >> std::quoted(name) >> std::quoted(config)) || name != expected_name ||
        normalize_config(config) != expected_config)
        throw std::runtime_error("Invalid portlib ownership record: " + manifest.string());
    std::vector<fs::path> paths;
    std::set<std::string> unique;
    std::string value;
    while (input >> std::quoted(value)) {
        fs::path relative(value);
        if (relative.empty() || relative.is_absolute())
            throw std::runtime_error("Invalid owned path in portlib record: " + manifest.string());
        for (const auto& component : relative)
            if (component == "." || component == "..")
                throw std::runtime_error("Unsafe owned path in portlib record: " + value);
        if (!unique.insert(relative.generic_string()).second)
            throw std::runtime_error("Duplicate owned path in portlib record: " + value);
        paths.push_back(relative);
    }
    if (!input.eof()) throw std::runtime_error("Could not parse portlib ownership record: " + manifest.string());
    return paths;
}
}

int uninstall_managed_port(const Workspace& workspace, const Profile& profile,
                           const Project& project, Log log) {
    if (!valid_package_id(project.name)) throw std::runtime_error("Select a valid package name with --name");
    const std::string configuration = normalize_config(project.config);
    const fs::path prefix = fs::weakly_canonical(workspace.prefix(profile, project.android_abi));
    const fs::path manifests = prefix / "manifests";
    const fs::path owner = manifests / (project.name + "-" + configuration + ".port");
    if (!fs::is_regular_file(owner)) throw std::runtime_error("Package ownership record is missing: " + owner.string());
    const fs::path lock = manifests / ".proteus-port-promotion.lock";
    std::error_code error;
    if (!fs::create_directory(lock, error))
        throw std::runtime_error("Another portlib operation holds the prefix lock (or a stale lock exists): " + lock.string());
    struct LockGuard { fs::path path; ~LockGuard() { std::error_code ignored; fs::remove(path, ignored); } } guard{lock};

    const auto paths = read_owned_paths(owner, project.name, configuration);
    if (paths.empty()) throw std::runtime_error("Package ownership record contains no files: " + owner.string());
    std::vector<fs::path> absolute_paths;
    absolute_paths.reserve(paths.size());
    for (const auto& relative : paths) {
        const fs::path path = prefix / relative;
        const fs::path parent = fs::weakly_canonical(path.parent_path());
        const fs::path parent_relative = parent.lexically_relative(prefix);
        if (parent_relative.empty() || parent_relative.is_absolute() || *parent_relative.begin() == "..")
            throw std::runtime_error("Owned path resolves outside Proteus prefix: " + path.string());
        if (fs::is_symlink(path)) throw std::runtime_error("Refusing to remove a symlink from the Proteus prefix: " + path.string());
        if (fs::exists(path) && !fs::is_regular_file(path))
            throw std::runtime_error("Owned path is not a regular file: " + path.string());
        absolute_paths.push_back(path);
    }

    for (const auto& entry : fs::directory_iterator(manifests)) {
        if (entry.path() == owner || entry.path().extension() != ".port") continue;
        std::ifstream input(entry.path());
        std::string other_name, other_config, owned;
        if (!(input >> std::quoted(other_name) >> std::quoted(other_config)))
            throw std::runtime_error("Cannot establish file ownership because a manifest is invalid: " + entry.path().string());
        while (input >> std::quoted(owned)) {
            for (const auto& relative : paths)
                if (fs::path(owned) == relative)
                    throw std::runtime_error("Cannot uninstall " + project.name + "; " + relative.string() +
                        " is also recorded as owned by " + other_name + " [" + other_config + "]");
        }
        if (!input.eof()) throw std::runtime_error("Cannot parse ownership manifest: " + entry.path().string());
    }

    std::size_t removed = 0;
    std::size_t already_missing = 0;
    for (const auto& path : absolute_paths) {
        if (!fs::exists(path)) { ++already_missing; continue; }
        error.clear();
        if (!fs::remove(path, error) || error)
            throw std::runtime_error("Could not remove owned file " + path.string() +
                "; the ownership record remains so uninstall can be retried" +
                (error ? ": " + error.message() : std::string{}));
        ++removed;
    }
    error.clear();
    if (!fs::remove(owner, error) || error)
        throw std::runtime_error("Package files were removed but ownership record could not be removed: " + owner.string());
    log("Uninstalled " + project.name + " from Proteus-managed prefix " + prefix.string() +
        ": removed " + std::to_string(removed) + " files, found " +
        std::to_string(already_missing) + " already missing. Vendor SDK files were not touched.\n");
    return 0;
}

} // namespace proteus::host
