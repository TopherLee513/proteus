#include "host.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace proteus::host {

int prepare_manifest_port_source(const Workspace& workspace, const Profile& profile,
                                 const Project& project, Log log) {
    if (project.name.empty() || project.name == "sample")
        throw std::runtime_error("Select a package name with --name");
    if (project.name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-") != std::string::npos ||
        project.name == "." || project.name == "..")
        throw std::runtime_error("Invalid portlib package name: " + project.name);
    if (project.port_source.empty())
        throw std::runtime_error("Provide an unpacked source directory with --port-source");

    const fs::path source = fs::canonical(expand_path(project.port_source));
    if (!fs::is_directory(source) || !fs::is_regular_file(source / "CMakeLists.txt"))
        throw std::runtime_error("Port source must contain CMakeLists.txt: " + source.string());
    for (fs::recursive_directory_iterator it(source), end; it != end; ++it) {
        if (it->is_symlink()) {
            const fs::path target = fs::canonical(it->path());
            const fs::path relative_target = fs::relative(target, source);
            if (relative_target.empty() || relative_target.is_absolute() || *relative_target.begin() == "..")
                throw std::runtime_error("Refusing to patch a source tree with an escaping symlink: " + it->path().string());
        }
    }

    const std::string abi = profile.platform == "android" ? project.android_abi :
        (profile.platform == "linux" ? "native" : "default");
    const std::string toolchain = !profile.toolchain.empty() ? profile.toolchain :
        (!profile.cxx_compiler.empty() ? profile.cxx_compiler : "native-system-cxx");
    const auto plan = resolve_portlib_plan(load_portlib_repos(portlib_manifest_path()),
        {project.name}, profile.platform, abi, toolchain, project.config, "source", project.port_revision);
    if (plan.empty()) throw std::runtime_error("Source recipe plan is empty for " + project.name);
    const RepoLocation& recipe = plan.back().source;
    if (recipe.patches.empty())
        throw std::runtime_error("Selected source recipe has no patch series: " + project.name + " on " + profile.platform);

    const fs::path data_root = fs::canonical(proteus_data_dir());
    std::uint64_t hash = UINT64_C(14695981039346656037);
    for (unsigned char byte : plan.back().cache_key) {
        hash ^= byte;
        hash *= UINT64_C(1099511628211);
    }
    std::ostringstream key;
    key << std::hex << std::setfill('0') << std::setw(16) << hash;
    const fs::path parent = workspace.root / "cache" / "prepared-portlibs" /
        profile.platform / project.name;
    const fs::path destination = parent / key.str();
    const fs::path partial = destination.string() + ".partial";
    if (fs::exists(destination) || fs::exists(partial))
        throw std::runtime_error("Prepared source destination already exists; refusing to overwrite: " +
            (fs::exists(destination) ? destination : partial).string());

    fs::create_directories(parent);
    fs::copy(source, partial, fs::copy_options::recursive | fs::copy_options::copy_symlinks);
    log("Preparing a workspace-owned copy of " + source.string() + "\n");
    for (const std::string& relative_patch : recipe.patches) {
        const fs::path patch_path = fs::canonical(data_root / relative_patch);
        const fs::path relative_to_root = fs::relative(patch_path, data_root);
        if (relative_to_root.empty() || relative_to_root.is_absolute() || *relative_to_root.begin() == "..")
            throw std::runtime_error("Manifest patch escapes Proteus data directory: " + relative_patch);
        log("Applying patch " + relative_patch + "\n");
        const int result = run({"patch", "--batch", "--forward", "-p1", "-d", partial.string(),
            "-i", patch_path.string()}, log);
        if (result != 0)
            throw std::runtime_error("Patch sequence failed; partial source was preserved at " + partial.string());
    }
    std::error_code publish_error;
    fs::rename(partial, destination, publish_error);
    if (publish_error)
        throw std::runtime_error("Could not publish prepared source tree: " + publish_error.message());
    log("Prepared source: " + destination.string() + "\n"
        "Source was copied before patching; no upstream or SDK files were modified.\n"
        "No source build commands were run.\n");
    return 0;
}

int build_local_cmake_port(const Workspace& workspace, const Profile& profile,
                           const Project& project, Log log) {
    if (project.name.empty() || project.name == "sample")
        throw std::runtime_error("Select a package name with --name");
    if (project.name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-") != std::string::npos ||
        project.name == "." || project.name == "..")
        throw std::runtime_error("Invalid portlib package name: " + project.name);
    if (project.port_source.empty())
        throw std::runtime_error("Provide a local CMake source directory with --port-source");
    if (project.jobs < 1 || project.jobs > 256)
        throw std::runtime_error("Portlib build jobs must be between 1 and 256");

    std::string configuration = project.config;
    std::transform(configuration.begin(), configuration.end(), configuration.begin(),
        [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
    if (configuration != "debug" && configuration != "release" &&
        configuration != "relwithdebinfo" && configuration != "minsizerel")
        throw std::runtime_error("Unsupported CMake build configuration: " + project.config);

    const fs::path source = fs::canonical(expand_path(project.port_source));
    if (!fs::is_directory(source) || !fs::is_regular_file(source / "CMakeLists.txt"))
        throw std::runtime_error("Portlib source must be a directory containing CMakeLists.txt: " + source.string());
    const fs::path build_dir = workspace.root / "cache" / "_build" / "portlibs" /
        profile.platform / project.name / configuration;
    const fs::path stage = workspace.root / "cache" / "staged-portlibs" /
        profile.platform / project.name / configuration;
    if (fs::exists(stage))
        throw std::runtime_error("Portlib stage already exists; refusing to overwrite it: " + stage.string());
    const fs::path toolchain = proteus_data_dir() / "cmake" / "toolchains" / "Proteus.cmake";
    if (!fs::is_regular_file(toolchain))
        throw std::runtime_error("Proteus CMake dispatcher is missing: " + toolchain.string());

    fs::create_directories(build_dir.parent_path());
    fs::create_directories(stage.parent_path());
    Args configure = {"cmake", "-S", source.string(), "-B", build_dir.string(),
        "-DCMAKE_TOOLCHAIN_FILE=" + toolchain.string(), "-DPROTEUS_PLATFORM=" + profile.platform,
        "-DPROTEUS_WORKSPACE=" + workspace.root.string(), "-DCMAKE_BUILD_TYPE=" + project.config,
        "-DCMAKE_INSTALL_PREFIX=" + stage.string(), "-DBUILD_SHARED_LIBS=OFF"};
    if (!profile.sdk.empty()) configure.push_back("-DPROTEUS_SDK_ROOT=" + profile.sdk);
    if (!profile.toolchain.empty()) configure.push_back("-DPROTEUS_SDK_TOOLCHAIN=" + profile.toolchain);
    std::string source_kind = "local-cmake";
    const PortlibPlanItem* selected_recipe = nullptr;
    std::vector<PortlibPlanItem> plan;
    if (!project.port_revision.empty()) {
        const std::string abi = profile.platform == "android" ? project.android_abi :
            (profile.platform == "linux" ? "native" : "default");
        const std::string compiler = !profile.toolchain.empty() ? profile.toolchain :
            (!profile.cxx_compiler.empty() ? profile.cxx_compiler : "native-system-cxx");
        plan = resolve_portlib_plan(load_portlib_repos(portlib_manifest_path()),
            {project.name}, profile.platform, abi, compiler, project.config, "source", project.port_revision);
        if (plan.size() != 1)
            throw std::runtime_error("Manifest port build expects exactly one source recipe: " + project.name);
        selected_recipe = &plan.front();
        for (const auto& option : selected_recipe->source.cmake_options)
            configure.push_back(option);
        source_kind = "manifest-source-cmake";
    }
    log(std::string(selected_recipe ? "Manifest-recipe" : "Local") + " CMake portlib build (no source fetch)\nSource: " + source.string() +
        "\nBuild: " + build_dir.string() + "\nStage: " + stage.string() + "\n");
    if (selected_recipe) {
        log("Recipe: " + selected_recipe->id + " @ " + selected_recipe->source.revision + "\n");
        for (const auto& option : selected_recipe->source.cmake_options)
            log("Manifest option: " + option + "\n");
        if (!selected_recipe->source.patches.empty())
            log("Note: this command does not apply recipe patches; pass a source tree prepared with port-prepare.\n");
    }
    int result = run(configure, log);
    if (result != 0) return result;
    result = run({"cmake", "--build", build_dir.string(), "--parallel", std::to_string(project.jobs)}, log);
    if (result != 0) return result;
    result = run({"cmake", "--install", build_dir.string()}, log);
    if (result != 0) return result;

    std::ifstream installed_files(build_dir / "install_manifest.txt");
    if (!installed_files)
        throw std::runtime_error("CMake install reported success without install_manifest.txt");
    nlohmann::json files = nlohmann::json::array();
    std::string installed_path;
    while (std::getline(installed_files, installed_path)) {
        if (installed_path.empty()) continue;
        const fs::path absolute = fs::weakly_canonical(installed_path);
        const fs::path relative = fs::relative(absolute, stage);
        if (relative.empty() || relative.is_absolute() || *relative.begin() == ".." ||
            !fs::is_regular_file(absolute))
            throw std::runtime_error("CMake install manifest contains a missing or out-of-stage path: " + installed_path);
        files.push_back(relative.generic_string());
    }
    if (files.empty()) throw std::runtime_error("CMake install produced no files; stage is not a package");

    std::string fingerprint;
    const fs::path fingerprint_path = build_dir / "proteus-toolchain-fingerprint.txt";
    if (fs::is_regular_file(fingerprint_path)) {
        std::ifstream input(fingerprint_path);
        std::getline(input, fingerprint);
    }
    const nlohmann::json receipt = {{"schema_version", 1}, {"id", project.name},
        {"platform", profile.platform}, {"configuration", configuration},
        {"source_kind", source_kind}, {"source", source.string()},
        {"recipe_revision", selected_recipe ? selected_recipe->source.revision : std::string{}},
        {"recipe_cache_key", selected_recipe ? selected_recipe->cache_key : std::string{}},
        {"cmake_options", selected_recipe ? selected_recipe->source.cmake_options : std::vector<std::string>{}},
        {"toolchain_fingerprint", fingerprint}, {"files", files}};
    std::ofstream output(stage / ".proteus-portlib.json", std::ios::binary | std::ios::out | std::ios::trunc);
    output << receipt.dump(2) << "\n";
    output.close();
    if (!output)
        throw std::runtime_error("Could not write staged portlib provenance receipt: " + (stage / ".proteus-portlib.json").string());
    log("Portlib built and installed to isolated staging prefix. It has not been merged into the target sysroot.\n");
    return 0;
}

} // namespace proteus::host
