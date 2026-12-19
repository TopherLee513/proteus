#include <proteus/gfx_gx2.h>

int proteus_gx2_external_c_abi_link(void) {
    ProteusGfxGx2Result (*set_budget)(uint32_t) = proteus_gfx_gx2_set_memory_budget;
    ProteusGfxGx2Result (*get_stats)(ProteusGfxMemoryStats *) =
        proteus_gfx_gx2_get_memory_stats;
    ProteusGfxGx2Result (*begin_frame)(void) = proteus_gfx_gx2_wiiu_begin_frame;
    ProteusGfxGx2Result (*begin_target)(ProteusGfxGx2RenderTarget *, const float[4]) =
        proteus_gfx_gx2_render_target_begin;
    ProteusGfxGx2Result (*end_target)(ProteusGfxGx2RenderTarget *) =
        proteus_gfx_gx2_render_target_end;
    ProteusGfxGx2Result (*begin_display)(ProteusGfxGx2WiiUDisplay, const float[4]) =
        proteus_gfx_gx2_wiiu_begin_display;
    return set_budget != 0 && get_stats != 0 && begin_frame != 0 &&
        begin_target != 0 && end_target != 0 && begin_display != 0;
}
