#include "host.hpp"

#include <iostream>

int main() {
    using namespace proteus::host;
    const auto tools = load_tool_catalog(tool_manifest_path());
    const ToolRecipe* cafeglsl = nullptr;
    const ToolRecipe* rexglue = nullptr;
    for (const auto& tool : tools) {
        if (tool.id == "cafeglsl-linux-x86_64") cafeglsl = &tool;
        if (tool.id == "rexglue") rexglue = &tool;
    }
    if (!cafeglsl || !rexglue) {
        std::cerr << "expected host-tool recipes are absent\n";
        return 1;
    }
    if (cafeglsl->role != "host-shader-compiler" || cafeglsl->platform != "wiiu" ||
        cafeglsl->version != "1.0.0-rc1" || cafeglsl->host != "linux-x86_64" ||
        cafeglsl->sha256 != "fdbd561539080f1db74ec3f248edee4e1988d329a4d20f2273c72adf55015f97" ||
        !cafeglsl->pre_release || !cafeglsl->not_a_target_sdk || cafeglsl->status != "catalog-only") {
        std::cerr << "CafeGLSL provenance or target/host classification is invalid\n";
        return 1;
    }
    if (rexglue->role != "host-recompiler" || rexglue->platform != "xbox360" ||
        !rexglue->not_a_target_sdk) {
        std::cerr << "ReXGlue must remain a distinct host tool, not an Xbox 360 SDK\n";
        return 1;
    }
    return 0;
}
