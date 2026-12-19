#include <proteus/gfx_rsx.h>

int proteus_gfx_rsx_c_abi_probe(void) {
    ProteusGfxRsxResult (*draw_mvp)(void *, const ProteusGfxRsxPipeline *,
        const ProteusGfxRsxMesh *, const float[16]) = proteus_gfx_rsx_draw_mesh_mvp;
    ProteusGfxRsxResult (*draw_textured_mvp)(void *, const ProteusGfxRsxPipeline *,
        const ProteusGfxRsxMesh *, const ProteusGfxRsxTexture *, const float[16]) =
        proteus_gfx_rsx_draw_mesh_textured_mvp;
    ProteusGfxRsxResult (*draw_range)(void *, const ProteusGfxRsxPipeline *,
        const ProteusGfxRsxMesh *, uint32_t, uint32_t) = proteus_gfx_rsx_draw_mesh_range;
    ProteusGfxRsxResult (*set_viewport_scissor)(void *, uint16_t, uint16_t, uint16_t,
        uint16_t, uint16_t, uint16_t, uint16_t, uint16_t, uint8_t, uint8_t) =
        proteus_gfx_rsx_set_viewport_scissor;
    return draw_mvp != 0 && draw_textured_mvp != 0 && draw_range != 0 &&
           set_viewport_scissor != 0;
}
