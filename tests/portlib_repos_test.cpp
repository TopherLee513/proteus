#include "host.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <system_error>
static int fail(int line) { std::cerr << "portlib manifest assertion failed at line " << line << "\n"; return 1; }
int main() {
    using namespace proteus::host;
    auto repos = load_portlib_repos(portlib_manifest_path());
    const PortlibRepo* sdl = nullptr;
    const PortlibRepo* zlib = nullptr;
    const PortlibRepo* entt = nullptr;
    const PortlibRepo* libpng = nullptr;
    const PortlibRepo* sdl2_image = nullptr;
    const PortlibRepo* sdl2_ttf = nullptr;
    for (const auto& repo : repos) {
        if (repo.id == "sdl2") sdl = &repo;
        if (repo.id == "zlib") zlib = &repo;
        if (repo.id == "entt") entt = &repo;
        if (repo.id == "libpng") libpng = &repo;
        if (repo.id == "sdl2_image") sdl2_image = &repo;
        if (repo.id == "sdl2_ttf") sdl2_ttf = &repo;
    }
    if (!sdl || !zlib || !sdl2_image || !sdl2_ttf) {
        std::cerr << "missing manifest entries\n";
        return fail(__LINE__);
    }
    const auto vita_preferred = resolve_portlib_plan(repos, {"sdl2"}, "vita", "armv7", "vita-toolchain",
        "release");
    const auto vita_source = resolve_portlib_plan(repos, {"sdl2"}, "vita", "armv7", "vita-toolchain",
        "release", "source");
    if (vita_preferred.size() != 1 || vita_preferred.front().mode != "sdk-package" ||
        vita_preferred.front().package != "sdl2" || vita_source.size() != 1 ||
        vita_source.front().mode != "source" || vita_source.front().package != "proteus-sdl2-2.32.10-vita")
        return fail(__LINE__);
    const auto ps3_sdl_232 = resolve_portlib_plan(repos, {"sdl2"}, "ps3", "ppu64", "ppu-gcc-7.2",
        "release", "source", "2.32.10");
    if (ps3_sdl_232.size() != 1 || ps3_sdl_232.front().source.revision != "2.32.10" ||
        ps3_sdl_232.front().package != "proteus-sdl2-2.32.10-psl1ght") return fail(__LINE__);
    if (sdl->upstream.revision != "release-2.32.0") return fail(__LINE__);
    bool ogc_gamecube = false;
    bool ogc_wii = false;
    bool ps3_patch = false;
    bool ps3_geometry = false;
    bool ps3_232 = false;
    bool xbox_patch = false;
    bool vita_patch = false;
    bool wiiu = false;
    for (const auto& port : sdl->ports) {
        if (port.platform == "wiiu" && port.source.url.find("devkitPro/SDL.git") != std::string::npos && port.source.revision == "wiiu-sdl2-2.32") wiiu = true;
        if ((port.platform == "gamecube" || port.platform == "wii") &&
            port.source.package == "proteus-sdl2-2.32.10-ogc") {
            if (port.source.kind != "archive" || port.source.revision != "2.32.10" ||
                port.source.sha256 != "5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165" ||
                port.source.cmake_options != std::vector<std::string>{"-DSDL_SHARED=OFF", "-DSDL_STATIC=ON", "-DSDL_VIDEO=ON", "-DSDL_RENDER=ON", "-DSDL_HAPTIC=OFF", "-DSDL_HIDAPI=OFF", "-DSDL_SENSOR=OFF", "-DSDL_TEST=OFF", "-DSDL_TESTS=OFF"} ||
                port.source.patches.size() != 1 ||
                port.source.patches.front() != "recipes/patches/sdl2-2.32.10-ogc.patch" ||
                port.source.compatibility.empty()) return fail(__LINE__);
            if (port.platform == "gamecube") ogc_gamecube = true;
            else ogc_wii = true;
        }
        if (port.platform == "ps3" && port.source.package == "proteus-sdl2-psl1ght") {
            if (port.source.revision != "efbc3a495099647939c1f939331d528c6687d918" ||
                port.source.patches.size() != 1 ||
                port.source.patches.front() != "recipes/patches/sdl2-2.0.13-psl1ght-rsxinit.patch" ||
                port.source.compatibility.find("2.0.13") == std::string::npos) return fail(__LINE__);
            ps3_patch = true;
        }
        if (port.platform == "ps3" && port.source.package == "proteus-sdl2-2.0.18-psl1ght-experimental") {
            if (port.source.revision != "2.0.18" ||
                port.source.patches.size() != 1 ||
                port.source.patches.front() != "recipes/patches/sdl2-2.0.18-psl1ght.patch" ||
                port.source.compatibility.find("SDL_RenderGeometry") == std::string::npos) return fail(__LINE__);
            ps3_geometry = true;
        }
        if (port.platform == "ps3" && port.source.package == "proteus-sdl2-2.32.10-psl1ght") {
            if (port.source.revision != "2.32.10" ||
                port.source.sha256 != "5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165" ||
                port.source.patches.size() != 2 ||
                port.source.cmake_options != std::vector<std::string>{"-DPSL1GHT=ON", "-DSDL_LIBC=ON", "-DSDL_SHARED=OFF", "-DSDL_STATIC=ON", "-DSDL_VIDEO=ON", "-DSDL_RENDER=ON", "-DSDL_HAPTIC=OFF", "-DSDL_HIDAPI=OFF", "-DSDL_SENSOR=OFF", "-DSDL_TEST=OFF", "-DSDL_TESTS=OFF"} ||
                port.source.patches.front() != "recipes/patches/sdl2-2.32.10-psl1ght.patch" ||
                port.source.patches.back() != "recipes/patches/sdl2-2.32.10-psl1ght-abi.patch" ||
                port.source.compatibility.find("SDL_RenderGeometry") == std::string::npos) return fail(__LINE__);
            ps3_232 = true;
        }
        if (port.platform == "xbox" && port.source.package == "proteus-sdl2-nxdk-2.0.9") {
            if (port.source.revision != "ac96ebbfa6ea1bfe6f27575f3d8b8a018a0141f8" ||
                port.source.patches.size() != 2 ||
                port.source.patches.front() != "recipes/patches/nxdk-sdl2-workspace-output.patch" ||
                port.source.patches.back() != "recipes/patches/nxdk-sdl2-geometry-backport.patch" ||
                port.source.compatibility.find("geometry") == std::string::npos) return fail(__LINE__);
            xbox_patch = true;
        }
        if (port.platform == "vita" && port.source.package == "proteus-sdl2-2.32.10-vita") {
            if (port.source.revision != "2.32.10" ||
                port.source.sha256 != "5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165" ||
                port.source.patches.size() != 1 ||
                port.source.patches.front() != "recipes/patches/sdl2-2.32.10-vita-hid-report.patch" ||
                port.source.compatibility.find("SceHidMouseReport") == std::string::npos) return fail(__LINE__);
            vita_patch = true;
        }
    }
    if (!wiiu || !ogc_gamecube || !ogc_wii || !ps3_patch || !ps3_geometry || !ps3_232 || !xbox_patch || !vita_patch) {
        std::cerr << "SDL2 platform recipe missing\n";
        return fail(__LINE__);
    }
    bool ppc = false;
    for (const auto& port : zlib->ports) {
        if (port.platform == "wiiu" && port.source.package == "ppc-zlib" && port.source.path == "ppc/zlib") ppc = true;
    }
    if (!ppc) return fail(__LINE__);
    const PortlibRepo* jsoncpp = nullptr;
    const PortlibRepo* nlohmann = nullptr;
    for (const auto& repo : repos) {
        if (repo.id == "jsoncpp") jsoncpp = &repo;
        if (repo.id == "nlohmann-json") nlohmann = &repo;
    }
    if (!jsoncpp || jsoncpp->upstream.revision != "1.9.6") return fail(__LINE__);
    bool wiiu_json = false;
    for (const auto& port : jsoncpp->ports) {
        if (port.platform == "wiiu" && port.source.package == "ppc-jsoncpp" && port.source.path == "ppc/json-cpp") wiiu_json = true;
    }
    if (!wiiu_json) return fail(__LINE__);
    bool ps3_stb_image = false;
    for (const auto& port : sdl2_image->ports) {
        if (port.platform == "ps3" && port.source.package == "proteus-sdl2-image-ps3") {
            if (port.source.revision != "4641fd73853a60a448a2f352a865633bec6140e8" ||
                port.source.cmake_options != std::vector<std::string>{"-DBUILD_SHARED_LIBS=OFF", "-DSDL2IMAGE_VENDORED=ON", "-DSDL2IMAGE_BACKEND_STB=ON", "-DSDL2IMAGE_SAMPLES=OFF", "-DSDL2IMAGE_TESTS=OFF", "-DSDL2IMAGE_INSTALL=ON"}) return fail(__LINE__);
            ps3_stb_image = true;
        }
    }
    bool ps3_ttf = false;
    for (const auto& port : sdl2_ttf->ports) {
        if (port.platform == "ps3" && port.source.package == "proteus-sdl2-ttf-ps3") {
            if (port.source.revision != "2a891473eaf05ba1707a4b7913e6c4db7de7458a" ||
                port.source.cmake_options != std::vector<std::string>{"-DBUILD_SHARED_LIBS=OFF", "-DSDL2TTF_VENDORED=OFF", "-DSDL2TTF_HARFBUZZ=OFF", "-DSDL2TTF_SAMPLES=OFF", "-DSDL2TTF_INSTALL=ON"}) return fail(__LINE__);
            ps3_ttf = true;
        }
    }
    if (!ps3_stb_image || !ps3_ttf) return fail(__LINE__);
    if (!nlohmann || nlohmann->upstream.revision != "v3.11.3") return fail(__LINE__);
    bool rejected_unported_target = false;
    try {
        (void)resolve_portlib_plan(repos, {"nlohmann-json"}, "wiiu", "ppc32",
            "devkitPPC-16", "release");
    } catch (const std::runtime_error& error) {
        rejected_unported_target = std::string(error.what()).find("no target recipe") != std::string::npos;
    }
    if (!rejected_unported_target) return fail(__LINE__);

    if (!entt || entt->license != "MIT" ||
        entt->upstream.revision != "4a2d1a8541228a90e02a873dba6a980506c42c03" ||
        entt->ports.size() != 3) return fail(__LINE__);
    bool entt_linux = false;
    bool entt_wiiu = false;
    bool entt_ps3 = false;
    for (const auto& port : entt->ports) {
        if (port.source.revision != entt->upstream.revision ||
            port.source.package != "proteus-entt-3.14.0") return fail(__LINE__);
        if (port.platform == "linux") entt_linux = true;
        else if (port.platform == "wiiu") entt_wiiu = true;
        else if (port.platform == "ps3") entt_ps3 = true;
        else return fail(__LINE__);
    }
    if (!entt_linux || !entt_wiiu || !entt_ps3) return fail(__LINE__);
    if (!libpng || libpng->dependencies.size() != 1 || libpng->dependencies.front().id != "zlib" ||
        libpng->dependencies.front().scope != "target") return fail(__LINE__);

    const auto plan_manifest = fs::temp_directory_path() /
        ("proteus-portlib-plan-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()) + ".json");
    {
        std::ofstream output(plan_manifest);
        output << R"({"version":1,"libraries":[
          {"id":"host-tool","name":"Host tool","upstream":{"url":"https://example.invalid/host.git","revision":"host-1"}},
          {"id":"zlib","name":"zlib","upstream":{"url":"https://example.invalid/zlib.git","revision":"zlib-1"},"ports":[{"platform":"wiiu","url":"https://example.invalid/zlib-wiiu.git","revision":"zlib-wiiu-1","package":"wiiu-zlib","cmake_options":["-DZLIB_BUILD_TESTING=OFF"]}]},
          {"id":"libpng","name":"libpng","upstream":{"url":"https://example.invalid/libpng.git","revision":"libpng-1"},"dependencies":[{"id":"zlib","scope":"target"}],"ports":[{"platform":"wiiu","url":"https://example.invalid/libpng-wiiu.git","revision":"libpng-wiiu-1","package":"wiiu-libpng"}]},
          {"id":"sample","name":"sample","upstream":{"url":"https://example.invalid/sample.git","revision":"sample-1"},"ports":[{"platform":"wiiu","url":"https://example.invalid/sample-wiiu.git","revision":"sample-wiiu-1","dependencies":[{"id":"host-tool","scope":"host"},{"id":"libpng","scope":"target"}]}]}
        ]})";
        if (!output) return fail(__LINE__);
    }
    const auto plan_repos = load_portlib_repos(plan_manifest);
    const auto plan = resolve_portlib_plan(plan_repos, {"sample"}, "wiiu", "ppc32", "devkitPPC-16",
        "release");
    std::error_code plan_remove_error;
    fs::remove(plan_manifest, plan_remove_error);
    if (plan_remove_error || plan.size() != 4 || plan[0].id != "host-tool" ||
        plan[0].scope != "host" || plan[0].platform != "host" || plan[1].id != "zlib" ||
        plan[1].source.cmake_options != std::vector<std::string>{"-DZLIB_BUILD_TESTING=OFF"} ||
        plan[1].cache_key.find("-DZLIB_BUILD_TESTING=OFF") == std::string::npos ||
        plan[2].id != "libpng" || plan[3].id != "sample" || plan[3].scope != "target" ||
        plan[3].platform != "wiiu" || plan[3].cache_key.find("ppc32") == std::string::npos) return fail(__LINE__);
    const auto debug_plan = resolve_portlib_plan(plan_repos, {"sample"}, "wiiu", "ppc32", "devkitPPC-16",
        "debug");
    if (debug_plan.size() != plan.size() || debug_plan[3].cache_key == plan[3].cache_key ||
        debug_plan[0].cache_key == plan[0].cache_key) return fail(__LINE__);

    const auto cycle_manifest = fs::temp_directory_path() /
        ("proteus-portlib-cycle-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()) + ".json");
    {
        std::ofstream output(cycle_manifest);
        output << R"({"version":1,"libraries":[
          {"id":"cycle-a","name":"A","upstream":{"url":"https://example.invalid/a.git","revision":"1"},"ports":[{"platform":"wiiu","url":"https://example.invalid/a-wiiu.git","revision":"1","dependencies":[{"id":"cycle-b","scope":"target"}]}]},
          {"id":"cycle-b","name":"B","upstream":{"url":"https://example.invalid/b.git","revision":"1"},"ports":[{"platform":"wiiu","url":"https://example.invalid/b-wiiu.git","revision":"1","dependencies":[{"id":"cycle-a","scope":"target"}]}]}
        ]})";
        if (!output) return fail(__LINE__);
    }
    bool rejected_cycle = false;
    try {
        (void)resolve_portlib_plan(load_portlib_repos(cycle_manifest), {"cycle-a"}, "wiiu", "ppc32",
            "devkitPPC-16", "release");
    } catch (const std::runtime_error& error) {
        rejected_cycle = std::string(error.what()).find("portlib dependency cycle") != std::string::npos;
    }
    std::error_code cycle_remove_error;
    fs::remove(cycle_manifest, cycle_remove_error);
    if (!rejected_cycle || cycle_remove_error) return fail(__LINE__);

    const auto invalid_manifest = fs::temp_directory_path() /
        ("proteus-invalid-portlib-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()) + ".json");
    {
        std::ofstream output(invalid_manifest);
        output << R"({"version":1,"libraries":[{"id":"bad","name":"bad","upstream":{"url":"https://example.invalid/source.git"},"ports":[{"platform":"linux","url":"https://example.invalid/port.git","patches":["../outside.patch"]}]}]})";
        if (!output) return fail(__LINE__);
    }
    bool rejected_path_escape = false;
    try {
        (void)load_portlib_repos(invalid_manifest);
    } catch (const std::runtime_error&) {
        rejected_path_escape = true;
    }
    std::error_code remove_error;
    fs::remove(invalid_manifest, remove_error);
    if (!rejected_path_escape || remove_error) {
        std::cerr << "unsafe repository patch path was not rejected or test file cleanup failed\n";
        return fail(__LINE__);
    }
    {
        std::ofstream output(invalid_manifest);
        output << R"({"version":1,"libraries":[{"id":"bad","name":"bad","upstream":{"url":"https://example.invalid/source.git"},"ports":[{"platform":"linux","url":"https://example.invalid/port.git","cmake_options":["-DCMAKE_TOOLCHAIN_FILE=/tmp/untrusted.cmake"]}]}]})";
        if (!output) return fail(__LINE__);
    }
    bool rejected_reserved_option = false;
    try {
        (void)load_portlib_repos(invalid_manifest);
    } catch (const std::runtime_error&) {
        rejected_reserved_option = true;
    }
    fs::remove(invalid_manifest, remove_error);
    if (!rejected_reserved_option || remove_error) return fail(__LINE__);
    return 0;
}
