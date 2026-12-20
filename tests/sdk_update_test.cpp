#include "host.hpp"

#include <cassert>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace proteus::host;

int main() {
    const auto base = fs::temp_directory_path() / "proteus-vita-update-fixture";
    std::error_code ec;
    fs::remove_all(base, ec);
    const auto sdk = base / "vita-sdk";
    const auto vdpm = sdk / "bin" / "vdpm";
    fs::create_directories(vdpm.parent_path());
    const auto vita_pacman = sdk / "libexec" / "vdpm" / "pacman";
    fs::create_directories(vita_pacman.parent_path());
    std::ofstream(vita_pacman) << "fixture";

    {
        std::ofstream script(vdpm);
        script << "#!/bin/sh\n"
                  "printf 'VITASDK=%s\\n' \"$VITASDK\"\n"
                  "printf 'ARG=%s\\n' \"$1\"\n";
    }
    fs::permissions(vdpm, fs::perms::owner_read | fs::perms::owner_write |
                               fs::perms::owner_exec,
                    fs::perm_options::replace);

    Workspace workspace(base / "workspace");
    Profile profile;
    profile.platform = "vita";
    profile.sdk = sdk.string();
    Project project;
    std::string output;
    const auto result = workspace.execute(
        "sdk-update", profile, project,
        [&](const std::string& chunk) { output += chunk; });
    assert(result == 0);
    assert(output.find("VITASDK=" + sdk.string()) != std::string::npos);
    assert(output.find("ARG=upgrade") != std::string::npos);

    const auto legacy_sdk = base / "legacy-vita-sdk";
    const auto legacy_vdpm = legacy_sdk / "bin" / "vdpm";
    fs::create_directories(legacy_vdpm.parent_path());
    {
        std::ofstream script(legacy_vdpm);
        script << "#!/bin/sh\nexit 1\n";
    }
    fs::permissions(legacy_vdpm, fs::perms::owner_read | fs::perms::owner_write |
                                    fs::perms::owner_exec,
                    fs::perm_options::replace);
    Profile legacy;
    legacy.platform = "vita";
    legacy.sdk = legacy_sdk.string();
    bool legacy_rejected = false;
    try {
        workspace.execute("sdk-update", legacy, project,
                          [](const std::string&) {});
    } catch (const std::runtime_error& error) {
        legacy_rejected = std::string(error.what()).find("legacy archive-only vdpm") !=
                          std::string::npos;
    }
    assert(legacy_rejected);

    Profile missing;
    missing.platform = "vita";
    missing.sdk = (base / "missing-sdk").string();
    bool rejected = false;
    try {
        workspace.execute("sdk-update", missing, project, [](const std::string&) {});
    } catch (const std::runtime_error& error) {
        rejected = std::string(error.what()).find("vdpm") != std::string::npos;
    }
    assert(rejected);

    const auto psp_sdk = base / "pspdev";
    const auto pacman = psp_sdk / "bin" / "psp-pacman";
    fs::create_directories(pacman.parent_path());
    {
        std::ofstream script(pacman);
        script << "#!/bin/sh\n"
                  "printf 'PSPDEV=%s\\n' \"$PSPDEV\"\n"
                  "printf 'PATH=%s\\n' \"$PATH\"\n"
                  "printf 'ARG1=%s\\n' \"$1\"\n"
                  "printf 'ARG2=%s\\n' \"$2\"\n";
    }
    fs::permissions(pacman, fs::perms::owner_read | fs::perms::owner_write |
                                fs::perms::owner_exec,
                    fs::perm_options::replace);

    Profile psp;
    psp.platform = "psp";
    psp.sdk = psp_sdk.string();
    output.clear();
    const auto psp_result = workspace.execute(
        "sdk-update", psp, project,
        [&](const std::string& chunk) { output += chunk; });
    assert(psp_result == 0);
    assert(output.find("PSPDEV=" + psp_sdk.string()) != std::string::npos);
    assert(output.find((psp_sdk / "bin").string()) != std::string::npos);
    assert(output.find("ARG1=-Syu") != std::string::npos);
    assert(output.find("ARG2=--noconfirm") != std::string::npos);

    Profile missing_psp;
    missing_psp.platform = "psp";
    missing_psp.sdk = (base / "missing-pspdev").string();
    rejected = false;
    try {
        workspace.execute("sdk-update", missing_psp, project,
                          [](const std::string&) {});
    } catch (const std::runtime_error& error) {
        rejected = std::string(error.what()).find("psp-pacman") != std::string::npos;
    }
    assert(rejected);

    for (const auto* platform : {"xbox360-xsdk", "xbox360-libxenon"}) {
        Profile xbox360;
        xbox360.platform = platform;
        xbox360.sdk = (base / platform).string();
        bool source_update_rejected = false;
        try {
            workspace.execute("sdk-update", xbox360, project,
                              [](const std::string&) {});
        } catch (const std::runtime_error& error) {
            source_update_rejected =
                std::string(error.what()).find("cannot be updated with git pull") !=
                std::string::npos;
        }
        assert(source_update_rejected);
    }

    fs::remove_all(base, ec);
    std::cout << "Vita and PSP SDK update fixtures passed\n";
}
