#include <proteus/gfx.h>

static ProteusGfxResult (*volatile create_device)(void *, ProteusGfxDevice **) =
    proteus_gfx_create_sdl2;
static ProteusGfxResult (*volatile capabilities)(const ProteusGfxDevice *,
    ProteusGfxCapabilitiesV1 *) = proteus_gfx_get_capabilities_v1;
static ProteusGfxResult (*volatile clear_color)(ProteusGfxDevice *, const uint8_t *) =
    proteus_gfx_clear_rgba8;
static ProteusGfxResult (*volatile draw_2d)(ProteusGfxDevice *, void *,
    const ProteusGfxVertex2D *, uint32_t, const uint32_t *, uint32_t) =
    proteus_gfx_draw_triangles_2d;
static ProteusGfxResult (*volatile draw_3d)(ProteusGfxDevice *, void *,
    const ProteusGfxVertex3D *, uint32_t, const uint32_t *, uint32_t, const float *) =
    proteus_gfx_draw_triangles_3d;
static ProteusGfxResult (*volatile set_blend)(ProteusGfxDevice *, ProteusGfxBlendMode) =
    proteus_gfx_set_blend_mode;
static ProteusGfxResult (*volatile present)(ProteusGfxDevice *) = proteus_gfx_present;
static ProteusGfxResult (*volatile wait_idle)(ProteusGfxDevice *) = proteus_gfx_wait_idle;
static void (*volatile destroy_device)(ProteusGfxDevice *) = proteus_gfx_destroy;

int main(void) {
    return create_device && capabilities && clear_color && draw_2d && draw_3d &&
        set_blend && present && wait_idle && destroy_device ? 0 : 1;
}
