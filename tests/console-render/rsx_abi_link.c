#include <proteus/gfx_rsx.h>

int proteus_rsx_external_c_abi_link(void) {
    ProteusGfxRsxResult (*draw_mvp)(void *, const ProteusGfxRsxPipeline *,
        const ProteusGfxRsxMesh *, const float[16]) = proteus_gfx_rsx_draw_mesh_mvp;
    ProteusGfxRsxResult (*draw_textured_mvp)(void *, const ProteusGfxRsxPipeline *,
        const ProteusGfxRsxMesh *, const ProteusGfxRsxTexture *, const float[16]) =
        proteus_gfx_rsx_draw_mesh_textured_mvp;
    return draw_mvp != 0 && draw_textured_mvp != 0;
}
