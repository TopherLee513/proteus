#include <proteus/gfx.h>

int main() {
    ProteusGfxCapabilitiesV1 capabilities{};
    capabilities.struct_size = sizeof(capabilities);
    auto * volatile create = &proteus_gfx_create_sdl2;
    auto * volatile query = &proteus_gfx_get_capabilities_v1;
    auto * volatile clear = &proteus_gfx_clear_rgba8;
    auto * volatile draw_2d = &proteus_gfx_draw_triangles_2d;
    auto * volatile draw_3d = &proteus_gfx_draw_triangles_3d;
    auto * volatile present = &proteus_gfx_present;
    auto * volatile destroy = &proteus_gfx_destroy;
    return !create || !query || !clear || !draw_2d || !draw_3d || !present || !destroy ||
        capabilities.api_version != 0;
}
