#include "host.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <sys/stat.h>

namespace fs = std::filesystem;

int main() {
  const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
  const auto root = fs::temp_directory_path() / ("proteus-xbox-lld-" + std::to_string(unique));
  const auto sdk = root / "nxdk";
  const auto project = root / "project";
  const auto ndk_bin = root / "ndk/toolchains/llvm/prebuilt/linux-x86_64/bin";
  const auto path_record = root / "cmake-path.txt";
  fs::create_directories(sdk / "bin");
  fs::create_directories(sdk / "share");
  fs::create_directories(project);
  fs::create_directories(ndk_bin);

  auto executable = [](const fs::path& path, const std::string& body) {
    std::ofstream output(path);
    output << "#!/bin/sh\n" << body << "\n";
    output.close();
    return chmod(path.c_str(), 0755) == 0;
  };
  if (!executable(sdk / "bin/nxdk-cc", "exit 0") ||
      !executable(sdk / "bin/nxdk-cxx", "exit 0") ||
      !executable(ndk_bin / "lld", "exit 0")) {
    std::cerr << "Could not create executable fixtures\n";
    fs::remove_all(root);
    return 1;
  }
  {
    std::ofstream toolchain(sdk / "share/toolchain-nxdk.cmake");
    toolchain << "if(NOT DEFINED ENV{NXDK_DIR})\nmessage(FATAL_ERROR \"NXDK_DIR unset\")\nendif()\n"
              << "set(CMAKE_SYSTEM_NAME Generic)\n"
              << "set(CMAKE_C_COMPILER \"$ENV{NXDK_DIR}/bin/nxdk-cc\" CACHE FILEPATH \"\" FORCE)\n"
              << "set(CMAKE_CXX_COMPILER \"$ENV{NXDK_DIR}/bin/nxdk-cxx\" CACHE FILEPATH \"\" FORCE)\n"
              << "set(CMAKE_C_COMPILER_FORCED TRUE)\nset(CMAKE_CXX_COMPILER_FORCED TRUE)\n"
              << "set(CMAKE_C_COMPILER_WORKS TRUE)\nset(CMAKE_CXX_COMPILER_WORKS TRUE)\n";
  }
  {
    std::ofstream cmake(project / "CMakeLists.txt");
    cmake << "cmake_minimum_required(VERSION 3.21)\nproject(xbox_lld_fixture C)\n"
          << "file(WRITE \"$ENV{PROTEUS_TEST_PATH}\" \"$ENV{PATH}\")\n";
  }

  proteus::host::Profile profile;
  profile.platform = "xbox";
  profile.sdk = sdk.string();
  profile.environment = "NXDK_DIR=" + sdk.string() + "\n" +
      "ANDROID_NDK_ROOT=" + (root / "ndk").string() + "\n" +
      "PATH=/usr/bin:/bin\n" +
      "PROTEUS_TEST_PATH=" + path_record.string();
  proteus::host::Project request;
  request.name = "lld-fixture";
  request.source = project.string();

  proteus::host::Workspace workspace(root / "workspace");
  std::string log;
  const auto result = workspace.execute("configure", profile, request,
      [&](const std::string& text) { log += text; });
  std::ifstream recorded(path_record);
  std::string configured_path;
  std::getline(recorded, configured_path);
  const auto expected = ndk_bin.string();
  const bool passed = result == 0 && configured_path.rfind(expected, 0) == 0 &&
      log.find("NXDK host LLD discovered from ANDROID_NDK_ROOT") != std::string::npos;
  if (!passed) {
    std::cerr << "NXDK NDK LLD environment setup failed\n" << log
              << "PATH=" << configured_path << "\n";
  }
  fs::remove_all(root);
  return passed ? 0 : 1;
}
