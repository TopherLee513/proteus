#include "host.hpp"
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <iostream>
#include <unistd.h>
int main() {
    using namespace proteus::host;
    unsetenv("PROTEUS_TARGET_ROOT");
    auto tmp = fs::temp_directory_path() / ("proteus-sysroot-" + std::to_string(getpid()));
    fs::remove_all(tmp);
    Workspace w(tmp);
    Profile native;
    native.platform = "linux";
    auto path = w.ensure_sysroot(native);
    if (path != w.prefix(native)) return 1;
    if (path != tmp / "platforms" / "linux") {
        std::cerr << "linux sysroot: " << path << "\n";
        return 1;
    }
    for (const char* part : {"include", "lib/pkgconfig", "share/pkgconfig", "manifests"}) {
        if (!fs::is_directory(path / part)) {
            std::cerr << "missing " << part << "\n";
            return 1;
        }
    }
    if (!fs::is_regular_file(path / ".proteus-sysroot")) return 1;
    std::ifstream record(path / "manifests" / "dependencies.json");
    std::string record_text((std::istreambuf_iterator<char>(record)), {});
    if (record_text.find("\"jsoncpp\"") == std::string::npos || record_text.find(PROTEUS_JSONCPP_VERSION) == std::string::npos) return 1;
    if (record_text.find("\"nlohmann-json\"") == std::string::npos || record_text.find(PROTEUS_NLOHMANN_JSON_VERSION) == std::string::npos) return 1;
    w.ensure_sysroot(native);
    Profile xenon;
    xenon.platform = "xbox360-libxenon";
    auto xenon_path = w.ensure_sysroot(xenon);
    if (xenon_path != tmp / "platforms" / "xbox360" / "libxenon") {
        std::cerr << "xbox sysroot: " << xenon_path << "\n";
        return 1;
    }
    auto names = w.sysroots();
    if (names.size() != 2 || names[0] != "linux" || names[1] != "xbox360-libxenon") {
        std::cerr << "sysroot list size " << names.size() << "\n";
        return 1;
    }
    auto override_root = tmp / "override";
    setenv("PROTEUS_TARGET_ROOT", override_root.c_str(), 1);
    Profile wiiu;
    wiiu.platform = "wiiu";
    auto wiiu_path = w.ensure_sysroot(wiiu);
    if (wiiu_path != override_root / "platforms" / "wiiu") {
        std::cerr << "override sysroot: " << wiiu_path << "\n";
        return 1;
    }
    fs::remove_all(tmp);
    return 0;
}
