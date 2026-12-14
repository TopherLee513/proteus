#include <proteus/gfx_sdl2.h>

static ProteusGfxSdl2Result (*volatile draw2d)(void *, void *, const ProteusGfxVertex2D *,
    uint32_t, const uint32_t *, uint32_t) = proteus_gfx_sdl2_draw_triangles_2d;
static ProteusGfxSdl2Result (*volatile draw3d)(void *, void *, const ProteusGfxVertex3D *,
    uint32_t, const uint32_t *, uint32_t, const float *) = proteus_gfx_sdl2_draw_triangles_3d;
static ProteusGfxSdl2Result (*volatile create_texture)(void *, const uint8_t *, uint32_t,
    uint32_t, uint32_t, void **) = proteus_gfx_sdl2_create_texture_rgba8;
static ProteusGfxSdl2Result (*volatile update_texture)(void *, const uint8_t *, uint32_t,
    uint32_t, uint32_t) = proteus_gfx_sdl2_update_texture_rgba8;
static void (*volatile destroy_texture)(void *) = proteus_gfx_sdl2_destroy_texture;

int main() {
    return draw2d && draw3d && create_texture && update_texture && destroy_texture ? 0 : 1;
}
