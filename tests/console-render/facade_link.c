#include <proteus/gfx.h>

static ProteusGfxResult (*volatile create_device)(void *, ProteusGfxDevice **) =
    proteus_gfx_create_sdl2;
static ProteusGfxResult (*volatile create_opengl)(void *, ProteusGfxDevice **) =
    proteus_gfx_create_opengl;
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
static ProteusGfxResult (*volatile mesh_create_2d)(ProteusGfxDevice *,
    const ProteusGfxVertex2D *, uint32_t, const uint32_t *, uint32_t, ProteusGfxMesh **) =
    proteus_gfx_mesh_create_2d;
static ProteusGfxResult (*volatile mesh_create_3d)(ProteusGfxDevice *,
    const ProteusGfxVertex3D *, uint32_t, const uint32_t *, uint32_t, ProteusGfxMesh **) =
    proteus_gfx_mesh_create_3d;
static ProteusGfxResult (*volatile mesh_update_2d)(ProteusGfxDevice *, ProteusGfxMesh *,
    const ProteusGfxVertex2D *, uint32_t, const uint32_t *, uint32_t) = proteus_gfx_mesh_update_2d;
static ProteusGfxResult (*volatile mesh_update_3d)(ProteusGfxDevice *, ProteusGfxMesh *,
    const ProteusGfxVertex3D *, uint32_t, const uint32_t *, uint32_t) = proteus_gfx_mesh_update_3d;
static ProteusGfxResult (*volatile mesh_bytes)(const ProteusGfxMesh *, uint64_t *) =
    proteus_gfx_mesh_memory_bytes;
static ProteusGfxResult (*volatile draw_mesh_2d)(ProteusGfxDevice *, const ProteusGfxMesh *, void *) =
    proteus_gfx_draw_mesh_2d;
static ProteusGfxResult (*volatile draw_mesh_3d)(ProteusGfxDevice *, const ProteusGfxMesh *,
    void *, const float *) = proteus_gfx_draw_mesh_3d;
static void (*volatile mesh_destroy)(ProteusGfxDevice *, ProteusGfxMesh *) =
    proteus_gfx_mesh_destroy;
static ProteusGfxResult (*volatile set_blend)(ProteusGfxDevice *, ProteusGfxBlendMode) =
    proteus_gfx_set_blend_mode;
static ProteusGfxResult (*volatile render_target_create)(ProteusGfxDevice *, uint32_t, uint32_t, void **) =
    proteus_gfx_render_target_create_rgba8;
static ProteusGfxResult (*volatile render_target_begin)(ProteusGfxDevice *, void *) =
    proteus_gfx_render_target_begin;
static ProteusGfxResult (*volatile render_target_end)(ProteusGfxDevice *) =
    proteus_gfx_render_target_end;
static void (*volatile render_target_destroy)(ProteusGfxDevice *, void *) =
    proteus_gfx_render_target_destroy;
static ProteusGfxResult (*volatile present)(ProteusGfxDevice *) = proteus_gfx_present;
static ProteusGfxResult (*volatile wait_idle)(ProteusGfxDevice *) = proteus_gfx_wait_idle;
static void (*volatile destroy_device)(ProteusGfxDevice *) = proteus_gfx_destroy;

int main(void) {
    return create_device && create_opengl && capabilities && clear_color && draw_2d && draw_3d &&
        mesh_create_2d && mesh_create_3d && mesh_update_2d && mesh_update_3d &&
        mesh_bytes && draw_mesh_2d && draw_mesh_3d &&
        mesh_destroy && set_blend && render_target_create && render_target_begin &&
        render_target_end && render_target_destroy && present && wait_idle && destroy_device ? 0 : 1;
}
