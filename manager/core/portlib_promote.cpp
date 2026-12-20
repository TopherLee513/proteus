#include "host.hpp"
#include "content_hash.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace proteus::host {

int promote_staged_cmake_port(const Workspace& workspace, const Profile& profile,
                              const Project& project, Log log) {
    if (project.name.empty() || project.name == "sample" ||
        project.name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-") != std::string::npos ||
        project.name == "." || project.name == "..")
        throw std::runtime_error("Select a valid package name with --name");
    std::string configuration = project.config;
    std::transform(configuration.begin(), configuration.end(), configuration.begin(),
        [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
    const fs::path stage = workspace.root / "cache" / "staged-portlibs" /
        profile.platform / project.name / configuration;
    const fs::path receipt_path = stage / ".proteus-portlib.json";
    std::ifstream receipt_input(receipt_path);
    if (!receipt_input) throw std::runtime_error("Staged package receipt is missing: " + receipt_path.string());
    nlohmann::json receipt;
    try { receipt_input >> receipt; }
    catch (const nlohmann::json::exception& error) {
        throw std::runtime_error("Invalid staged package receipt: " + std::string(error.what()));
    }
    if (receipt.value("schema_version", 0) != 1 || receipt.value("id", "") != project.name ||
        receipt.value("platform", "") != profile.platform ||
        receipt.value("configuration", "") != configuration ||
        !receipt.contains("files") || !receipt.at("files").is_array() || receipt.at("files").empty())
        throw std::runtime_error("Staged package receipt does not match the requested package, platform, and configuration");

    const fs::path prefix = workspace.prefix(profile, project.android_abi);
    const fs::path manifests = prefix / "manifests";
    const fs::path owner = manifests / (project.name + "-" + configuration + ".port");
    const fs::path digest_owner = owner.string() + ".json";
    const fs::path lock = manifests / ".proteus-port-promotion.lock";
    fs::create_directories(manifests);
    std::error_code error;
    if (!fs::create_directory(lock, error))
        throw std::runtime_error("Another portlib promotion holds the prefix lock (or a stale lock exists): " + lock.string());
    struct LockGuard {
        fs::path path;
        ~LockGuard() { std::error_code ignored; fs::remove(path, ignored); }
    } lock_guard{lock};

    if (fs::exists(owner) || fs::exists(digest_owner))
        throw std::runtime_error("Package is already registered in the Proteus prefix: " + owner.string());
    const fs::path canonical_stage = fs::canonical(stage);
    const fs::path canonical_prefix = fs::weakly_canonical(prefix);
    std::vector<std::pair<fs::path, fs::path>> files;
    for (const auto& item : receipt.at("files")) {
        if (!item.is_string()) throw std::runtime_error("Staged package receipt contains a non-string file path");
        const fs::path relative(item.get<std::string>());
        if (relative.empty() || relative.is_absolute()) throw std::runtime_error("Staged package contains an invalid relative path");
        for (const auto& component : relative)
            if (component == ".." || component == ".") throw std::runtime_error("Staged package path escapes its prefix: " + relative.string());
        const fs::path source = fs::canonical(canonical_stage / relative);
        const fs::path source_relative = source.lexically_relative(canonical_stage);
        if (source_relative.empty() || source_relative.is_absolute() || *source_relative.begin() == ".." || !fs::is_regular_file(source))
            throw std::runtime_error("Staged package file is missing or escapes its stage: " + relative.string());
        const fs::path destination = canonical_prefix / relative;
        if (fs::exists(destination)) throw std::runtime_error("Portlib promotion collision; destination already exists: " + destination.string());
        fs::path parent = canonical_prefix;
        auto component = relative.begin();
        for (; component != relative.end(); ++component) {
            auto next = component;
            ++next;
            if (next == relative.end()) break;
            parent /= *component;
            if (fs::is_symlink(parent))
                throw std::runtime_error("Portlib destination traverses a symlink outside managed prefix: " + parent.string());
        }
        files.emplace_back(source, destination);
    }

    std::vector<fs::path> published;
    std::vector<fs::path> temporaries;
    bool owner_published = false;
    bool digest_owner_published = false;
    const auto rollback = [&] {
        if (digest_owner_published) { std::error_code ignored; fs::remove(digest_owner, ignored); }
        if (owner_published) { std::error_code ignored; fs::remove(owner, ignored); }
        for (const auto& path : published) { std::error_code ignored; fs::remove(path, ignored); }
        for (const auto& path : temporaries) { std::error_code ignored; fs::remove(path, ignored); }
    };
    try {
        for (const auto& [source, destination] : files) {
            fs::create_directories(destination.parent_path());
            const fs::path temporary = destination.string() + ".proteus-tmp";
            if (fs::exists(temporary)) throw std::runtime_error("Temporary promotion path already exists: " + temporary.string());
            fs::copy_file(source, temporary, fs::copy_options::none);
            temporaries.push_back(temporary);
            fs::create_hard_link(temporary, destination);
            published.push_back(destination);
            fs::remove(temporary);
            temporaries.pop_back();
        }
        const fs::path owner_temp = owner.string() + ".tmp";
        if (fs::exists(owner_temp)) throw std::runtime_error("Temporary ownership record already exists: " + owner_temp.string());
        {
            std::ofstream output(owner_temp, std::ios::binary | std::ios::out | std::ios::trunc);
            output << std::quoted(project.name) << ' ' << std::quoted(project.config) << '\n';
            for (const auto& item : receipt.at("files")) output << std::quoted(item.get<std::string>()) << '\n';
            output.close();
            if (!output) throw std::runtime_error("Could not write portlib ownership record: " + owner_temp.string());
        }
        temporaries.push_back(owner_temp);
        fs::create_hard_link(owner_temp, owner);
        owner_published = true;
        fs::remove(owner_temp);
        temporaries.pop_back();

        nlohmann::json digest_files = nlohmann::json::array();
        for (const auto& [source, destination] : files) {
            const auto relative = destination.lexically_relative(canonical_prefix);
            digest_files.push_back({{"path", relative.generic_string()}, {"sha256", file_sha256(destination)}});
        }
        const nlohmann::json digest_receipt = {{"schema_version", 1}, {"id", project.name},
            {"platform", profile.platform}, {"configuration", configuration}, {"files", digest_files}};
        const fs::path digest_temp = digest_owner.string() + ".tmp";
        if (fs::exists(digest_temp)) throw std::runtime_error("Temporary package digest record already exists: " + digest_temp.string());
        {
            std::ofstream output(digest_temp, std::ios::binary | std::ios::out | std::ios::trunc);
            output << digest_receipt.dump(2) << '\n';
            output.close();
            if (!output) throw std::runtime_error("Could not write package digest record: " + digest_temp.string());
        }
        temporaries.push_back(digest_temp);
        fs::create_hard_link(digest_temp, digest_owner);
        digest_owner_published = true;
        fs::remove(digest_temp);
        temporaries.pop_back();
    } catch (...) {
        rollback();
        throw;
    }
    log("Promoted " + project.name + " into Proteus-managed prefix " + canonical_prefix.string() +
        " (" + std::to_string(files.size()) + " files). Vendor SDK directories were not modified.\n");
    return 0;
}

} // namespace proteus::host
