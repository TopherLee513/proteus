#include "host.hpp"
#include <iostream>
#include <string>
int main() {
    using namespace proteus::host;
    auto repos = load_portlib_repos(portlib_manifest_path());
    const PortlibRepo* sdl = nullptr;
    const PortlibRepo* zlib = nullptr;
    for (const auto& repo : repos) {
        if (repo.id == "sdl2") sdl = &repo;
        if (repo.id == "zlib") zlib = &repo;
    }
    if (!sdl || !zlib) {
        std::cerr << "missing manifest entries\n";
        return 1;
    }
    if (sdl->upstream.revision != "release-2.32.0") return 1;
    bool wiiu = false;
    for (const auto& port : sdl->ports) {
        if (port.platform == "wiiu" && port.source.url.find("devkitPro/SDL.git") != std::string::npos && port.source.revision == "wiiu-sdl2-2.32") wiiu = true;
    }
    if (!wiiu) {
        std::cerr << "wiiu SDL fork missing\n";
        return 1;
    }
    bool ppc = false;
    for (const auto& port : zlib->ports) {
        if (port.platform == "wiiu" && port.source.package == "ppc-zlib" && port.source.path == "ppc/zlib") ppc = true;
    }
    if (!ppc) return 1;
    const PortlibRepo* jsoncpp = nullptr;
    const PortlibRepo* nlohmann = nullptr;
    for (const auto& repo : repos) {
        if (repo.id == "jsoncpp") jsoncpp = &repo;
        if (repo.id == "nlohmann-json") nlohmann = &repo;
    }
    if (!jsoncpp || jsoncpp->upstream.revision != "1.9.6") return 1;
    bool wiiu_json = false;
    for (const auto& port : jsoncpp->ports) {
        if (port.platform == "wiiu" && port.source.package == "ppc-jsoncpp" && port.source.path == "ppc/json-cpp") wiiu_json = true;
    }
    if (!wiiu_json) return 1;
    if (!nlohmann || nlohmann->upstream.revision != "v3.11.3") return 1;
    return 0;
}
