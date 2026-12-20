#include "host.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <stdexcept>

namespace proteus::host {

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
    log("Local CMake portlib build (no source fetch)\nSource: " + source.string() +
        "\nBuild: " + build_dir.string() + "\nStage: " + stage.string() + "\n");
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
        {"source_kind", "local-cmake"}, {"source", source.string()},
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
