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

std::vector<ProjectResourceEntry> list_project_resources(
    const fs::path& project_root, const fs::path& relative_directory,
    ProjectResourceFilter filter) {
    if (relative_directory.is_absolute() || relative_directory.has_root_name())
        throw std::runtime_error("Project resource directory must be relative");
    for (const auto& component : relative_directory)
        if (component == "..")
            throw std::runtime_error("Project resource directory cannot escape the project root");

    std::error_code ec;
    const auto root = fs::canonical(project_root, ec);
    if (ec || !fs::is_directory(root, ec) || ec)
        throw std::runtime_error("Project resource root is not a readable directory: " + project_root.string());
    const auto relative = relative_directory.lexically_normal();
    const auto directory = (root / relative).lexically_normal();
    if (!fs::is_directory(directory, ec) || ec)
        throw std::runtime_error("Project resource directory does not exist: " + relative.generic_string());

    const auto accepts_file = [filter](std::string extension) {
        std::transform(extension.begin(), extension.end(), extension.begin(),
            [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
        const auto one_of = [&extension](std::initializer_list<const char*> choices) {
            return std::any_of(choices.begin(), choices.end(), [&extension](const char* choice) {
                return extension == choice;
            });
        };
        switch (filter) {
            case ProjectResourceFilter::Image:
                return one_of({".png", ".jpg", ".jpeg", ".bmp", ".tga", ".webp"});
            case ProjectResourceFilter::Model:
                return one_of({".gltf", ".glb", ".obj"});
            case ProjectResourceFilter::Audio:
                return one_of({".wav", ".mp3", ".ogg", ".flac", ".mod", ".xm", ".it", ".s3m"});
            case ProjectResourceFilter::Video:
                return one_of({".mp4", ".m4v", ".mov", ".avi", ".mkv", ".webm"});
            case ProjectResourceFilter::Any:
                return true;
        }
        return false;
    };

    std::vector<ProjectResourceEntry> entries;
    for (fs::directory_iterator it(directory, ec), end; !ec && it != end; it.increment(ec)) {
        const auto path = it->path();
        const auto name = path.filename().string();
        if (name.empty() || name.front() == '.') continue;
        const auto status = it->symlink_status(ec);
        if (ec) break;
        if (fs::is_symlink(status)) continue;
        const bool is_directory = fs::is_directory(status);
        if (!is_directory && (!fs::is_regular_file(status) || !accepts_file(path.extension().string())))
            continue;
        const auto project_relative = fs::relative(path, root, ec);
        if (ec) break;
        entries.push_back({name, project_relative.generic_string(), is_directory});
    }
    if (ec)
        throw std::runtime_error("Cannot list project resources in '" + relative.generic_string() + "': " + ec.message());

    const auto folded = [](std::string value) {
        std::transform(value.begin(), value.end(), value.begin(),
            [](unsigned char byte) { return static_cast<char>(std::tolower(byte)); });
        return value;
    };
    std::sort(entries.begin(), entries.end(), [&folded](const ProjectResourceEntry& left,
                                                         const ProjectResourceEntry& right) {
        if (left.directory != right.directory) return left.directory;
        const auto left_folded = folded(left.name);
        const auto right_folded = folded(right.name);
        return left_folded == right_folded ? left.name < right.name : left_folded < right_folded;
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
