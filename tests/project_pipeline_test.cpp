#include "host.hpp"

#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace proteus::host;

namespace {
void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

void write(const fs::path& path, const std::string& contents) {
    std::ofstream output(path);
    output << contents;
    if (!output) throw std::runtime_error("Could not write fixture: " + path.string());
}
}

int main() {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto root = fs::temp_directory_path() / ("proteus external pipeline " + std::to_string(stamp));
    try {
        fs::create_directories(root);
        Workspace workspace(root / "workspace with spaces");
        std::string output;
        const auto capture = [&](const std::string& text) { output += text; };
        workspace.install_toolchain(capture);
        const auto installed_registry = workspace.toolchain_file().parent_path() / "platform-registry.json";
        require(fs::is_regular_file(installed_registry) && fs::file_size(installed_registry) > 0,
            "Workspace toolchain install omitted its versioned platform registry");
        const auto stale = workspace.root / "sources" / "proteus" / "proteus-toolchain";
        fs::create_directories(stale / "toolchains");
        fs::create_directories(stale / "modules");
        fs::remove(installed_registry);
        output.clear();
        workspace.install_toolchain(capture);
        require(fs::is_regular_file(installed_registry) && fs::file_size(installed_registry) > 0,
            "Stale downloaded toolchain without a platform registry blocked install");
        require(output.find("missing platform-registry.json") != std::string::npos,
            "Stale downloaded toolchain did not report the registry fallback");
        Profile profile;
        profile.platform = "linux";

        const auto standalone = root / "standalone source";
        fs::create_directories(standalone);
        write(standalone / "CMakeLists.txt",
            "cmake_minimum_required(VERSION 3.21)\n"
            "project(IndependentFixture LANGUAGES CXX)\n"
            "add_library(independent STATIC independent.cpp)\n"
            "install(TARGETS independent ARCHIVE DESTINATION lib)\n");
        write(standalone / "independent.cpp", "int independent_value() { return 23; }\n");
        Project project;
        project.name = "independent-cmake-fixture";
        project.source = standalone.string();
        project.jobs = 2;

        require(workspace.execute("configure", profile, project, capture) == 0,
            "Offline standalone CMake configure failed:\n" + output);
        require(workspace.execute("build", profile, project, capture) == 0,
            "Offline standalone CMake build failed:\n" + output);
        require(workspace.execute("install", profile, project, capture) == 0,
            "Offline standalone CMake install failed:\n" + output);
        const auto installed = workspace.prefix(profile) / "lib" / "libindependent.a";
        require(fs::is_regular_file(installed), "Standalone consumer archive was not installed");
        require(output.find("Proteus Engine") == std::string::npos,
            "Build-only external consumer unexpectedly reported Proteus Engine linkage");

        Project engineOptions;
        engineOptions.name = "proteus-engine";
        engineOptions.source = standalone.string();
        engineOptions.options =
            "-DPROTEUS_ENGINE_ENABLE_BOX2D=OFF\n"
            "-DPROTEUS_ENGINE_ENABLE_BULLET=OFF";
        require(workspace.execute("configure", profile, engineOptions, capture) == 0,
            "Manager rejected the optional physics Engine switches:\n" + output);

        const auto broken = root / "broken source";
        fs::create_directories(broken);
        write(broken / "CMakeLists.txt",
            "cmake_minimum_required(VERSION 3.21)\n"
            "project(BrokenFixture LANGUAGES CXX)\n"
            "add_executable(broken broken.cpp)\n");
        write(broken / "broken.cpp", "int main() { return missing_identifier; }\n");
        Project brokenProject;
        brokenProject.name = "broken-cmake-fixture";
        brokenProject.source = broken.string();
        require(workspace.execute("configure", profile, brokenProject, capture) == 0,
            "Broken fixture should configure before its compile failure:\n" + output);
        require(workspace.execute("build", profile, brokenProject, capture) != 0,
            "Broken external CMake build unexpectedly succeeded");
        require(output.find("missing_identifier") != std::string::npos,
            "External build failure was not forwarded to the caller log:\n" + output);

        fs::remove_all(root);
        std::cout << "Standalone offline CMake configure/build/install and failure logging passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::error_code ignored;
        fs::remove_all(root, ignored);
        std::cerr << error.what() << '\n';
        return 1;
    }
}
