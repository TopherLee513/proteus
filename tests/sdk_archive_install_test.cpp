#include "content_hash.hpp"
#include "host.hpp"

#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <cstdlib>

using namespace proteus::host;

int main() {
    const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto base = fs::temp_directory_path() / ("proteus-sdk-archive-" + std::to_string(nonce));
    const auto payload = base / "payload";
    const auto bin = base / "bin";
    const auto archive = base / "fixture.tar";
    std::error_code ignored;
    fs::create_directories(payload / "bin");
    fs::create_directories(bin);
    {
        std::ofstream marker(payload / "bin" / "psp-gcc");
        marker << "fixture compiler marker\n";
    }
    {
        std::ofstream curl(bin / "curl");
        curl << "#!/bin/sh\n"
                "out=\n"
                "while [ $# -gt 0 ]; do\n"
                "  if [ \"$1\" = --output ]; then shift; out=$1; fi\n"
                "  shift\n"
                "done\n"
                "cp -- \"$PROTEUS_TEST_ARCHIVE\" \"$out\"\n";
    }
    fs::permissions(bin / "curl", fs::perms::owner_read | fs::perms::owner_write |
                                       fs::perms::owner_exec, fs::perm_options::replace);
    if (run({"bsdtar", "-cf", archive.string(), "-C", payload.string(), "."},
            [](const std::string&) {}) != 0) {
        fs::remove_all(base, ignored);
        std::cerr << "Could not create archive fixture\n";
        return 1;
    }

    Workspace workspace(base / "workspace");
    Profile profile;
    profile.platform = "psp";
    profile.kind = "archive";
    profile.url = "https://fixture.invalid/pspdev.tar";
    const std::string original_path = std::getenv("PATH") ? std::getenv("PATH") : "";
    setenv("PATH", (bin.string() + ":" + original_path).c_str(), 1);
    setenv("PROTEUS_TEST_ARCHIVE", archive.c_str(), 1);
    Project project;
    const auto destination = workspace.sdk_dir(profile);
    bool mismatch_rejected = false;
    profile.sha256 = std::string(64, '0');
    std::string mismatch_output;
    int mismatch_result = -999;
    try {
        mismatch_result = workspace.execute("sdk-install", profile, project,
            [&](const std::string& chunk) { mismatch_output += chunk; });
    } catch (const std::runtime_error& error) {
        mismatch_rejected = std::string(error.what()).find("Archive checksum mismatch") != std::string::npos;
    }
    if (!mismatch_rejected) std::cerr << "Mismatch path result=" << mismatch_result << " output=" << mismatch_output;
    assert(mismatch_rejected);
    assert(!fs::exists(destination));

    profile.sha256 = file_sha256(archive);
    const auto installed = workspace.execute("sdk-install", profile, project,
                                              [](const std::string&) {});
    assert(installed == 0);
    assert(fs::is_regular_file(destination / "bin" / "psp-gcc"));
    bool overwrite_rejected = false;
    try {
        workspace.execute("sdk-install", profile, project, [](const std::string&) {});
    } catch (const std::runtime_error& error) {
        overwrite_rejected = std::string(error.what()).find("refusing overwrite") != std::string::npos;
    }
    assert(overwrite_rejected);

    Workspace cached_workspace(base / "cached-workspace");
    const auto cached_archive = cached_workspace.root / "cache/sdk-releases/psp-fixture.tar";
    fs::create_directories(cached_archive.parent_path());
    fs::copy_file(archive, cached_archive);
    const auto cached_digest = file_sha256(cached_archive);
    {
        std::ofstream metadata(cached_archive.parent_path() / "psp-latest.json");
        metadata << "{\"url\":\"https://fixture.invalid/pspdev.tar\",\"sha256\":\""
                 << cached_digest << "\",\"archive\":\"" << cached_archive.string() << "\"}\n";
    }
    Profile cached_profile;
    cached_profile.platform = "psp";
    cached_profile.kind = "archive";
    const auto cached_result = cached_workspace.execute(
        "sdk-install", cached_profile, project, [](const std::string&) {});
    assert(cached_result == 0);
    assert(fs::is_regular_file(cached_workspace.sdk_dir(cached_profile) / "bin/psp-gcc"));

    setenv("PATH", original_path.c_str(), 1);
    unsetenv("PROTEUS_TEST_ARCHIVE");
    fs::remove_all(base, ignored);
    return 0;
}
