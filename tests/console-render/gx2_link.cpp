#include <proteus/gfx_gx2.h>

extern "C" int proteus_gx2_external_c_abi_link(void);

int main() {
    auto * volatile set_memory_budget = &proteus_gfx_gx2_set_memory_budget;
    auto * volatile get_memory_stats = &proteus_gfx_gx2_get_memory_stats;
    auto * volatile create_target = &proteus_gfx_gx2_render_target_create;
    auto * volatile destroy_target = &proteus_gfx_gx2_render_target_destroy;
    auto * volatile begin_target = &proteus_gfx_gx2_render_target_begin;
    auto * volatile end_target = &proteus_gfx_gx2_render_target_end;
    auto * volatile target_texture = &proteus_gfx_gx2_render_target_texture;
    auto * volatile target_memory = &proteus_gfx_gx2_render_target_memory_bytes;
    return !set_memory_budget || !get_memory_stats || !create_target ||
           !destroy_target || !begin_target || !end_target || !target_texture ||
           !target_memory || !proteus_gx2_external_c_abi_link();
}
