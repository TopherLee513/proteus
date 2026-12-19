#include "host.hpp"
#include <iostream>
#include <string>
int main() {
    using namespace proteus::host;
    auto repos = load_portlib_repos(portlib_manifest_path());
    const PortlibRepo* sdl = nullptr;
    const PortlibRepo* zlib = nullptr;
    const PortlibRepo* entt = nullptr;
    for (const auto& repo : repos) {
        if (repo.id == "sdl2") sdl = &repo;
        if (repo.id == "zlib") zlib = &repo;
        if (repo.id == "entt") entt = &repo;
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

    if (!entt || entt->license != "MIT" ||
        entt->upstream.revision != "4a2d1a8541228a90e02a873dba6a980506c42c03" ||
        entt->ports.size() != 3) return 1;
    bool entt_linux = false;
    bool entt_wiiu = false;
    bool entt_ps3 = false;
    for (const auto& port : entt->ports) {
        if (port.source.revision != entt->upstream.revision ||
            port.source.package != "proteus-entt-3.14.0") return 1;
        if (port.platform == "linux") entt_linux = true;
        else if (port.platform == "wiiu") entt_wiiu = true;
        else if (port.platform == "ps3") entt_ps3 = true;
        else return 1;
    }
    if (!entt_linux || !entt_wiiu || !entt_ps3) return 1;
    return 0;
}
