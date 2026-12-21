#include "project.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <stdexcept>
#include <utility>

namespace proteus::host {

std::vector<ProjectLibraryEntry> scan_project_library(const fs::path& library_root) {
    std::vector<ProjectLibraryEntry> entries;
    std::error_code ec;
    if (!fs::exists(library_root, ec) || ec) return entries;
    if (!fs::is_directory(library_root, ec) || ec)
        throw std::runtime_error("Project library path is not a directory: " + library_root.string());
    for (fs::directory_iterator it(library_root, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_directory(ec) || ec) { ec.clear(); continue; }
        const auto folder = it->path().filename().string();
        if (folder.empty() || folder.front() == '.') continue;
        if (!fs::is_regular_file(it->path() / "proteus.project", ec)) { ec.clear(); continue; }
        ProjectLibraryEntry entry;
        entry.root = it->path();
        try { entry.metadata = load_project_metadata(entry.root); }
        catch (const std::exception& error) { entry.error = error.what(); }
        entries.push_back(std::move(entry));
    }
    if (ec) throw std::runtime_error("Cannot scan project library '" + library_root.string() + "': " + ec.message());
    std::sort(entries.begin(), entries.end(), [](const ProjectLibraryEntry& left,
                                                  const ProjectLibraryEntry& right) {
        std::string a = left.root.filename().string();
        std::string b = right.root.filename().string();
        std::transform(a.begin(), a.end(), a.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        std::transform(b.begin(), b.end(), b.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return a < b;
    });
    return entries;
}

fs::path load_project_library_root(const fs::path& workspace_root) {
    const auto setting = workspace_root / "project-library.path";
    std::ifstream input(setting, std::ios::binary);
    std::string value;
    if (input && std::getline(input, value) && !value.empty()) return expand_path(value).lexically_normal();
    return expand_path("~/dev/ProteusProjects").lexically_normal();
}

void save_project_library_root(const fs::path& workspace_root, const fs::path& library_root) {
    if (library_root.empty()) throw std::runtime_error("Project library path must not be empty");
    std::error_code ec;
    fs::create_directories(workspace_root, ec);
    if (ec) throw std::runtime_error("Cannot create workspace settings directory: " + ec.message());
    const auto destination = workspace_root / "project-library.path";
    const auto temporary = destination.string() + ".tmp";
    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output) throw std::runtime_error("Cannot write project library setting: " + temporary);
        output << fs::absolute(library_root).lexically_normal().string() << '\n';
        output.flush();
        if (!output) throw std::runtime_error("Failed writing project library setting: " + temporary);
    }
    fs::rename(temporary, destination, ec);
    if (ec) {
        fs::remove(temporary);
        throw std::runtime_error("Cannot publish project library setting: " + ec.message());
    }
}


} // namespace proteus::host
