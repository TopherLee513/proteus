#include <proteus/gfx_rsx.h>

int proteus_rsx_external_c_abi_link(void) {
    ProteusGfxRsxResult (*set_budget)(uint32_t) = proteus_gfx_rsx_set_memory_budget;
    ProteusGfxRsxResult (*get_stats)(ProteusGfxMemoryStats *) =
        proteus_gfx_rsx_get_memory_stats;
    ProteusGfxRsxResult (*draw_mvp)(void *, const ProteusGfxRsxPipeline *,
        const ProteusGfxRsxMesh *, const float[16]) = proteus_gfx_rsx_draw_mesh_mvp;
    ProteusGfxRsxResult (*draw_textured_mvp)(void *, const ProteusGfxRsxPipeline *,
        const ProteusGfxRsxMesh *, const ProteusGfxRsxTexture *, const float[16]) =
        proteus_gfx_rsx_draw_mesh_textured_mvp;
    return set_budget != 0 && get_stats != 0 && draw_mvp != 0 && draw_textured_mvp != 0;
}
