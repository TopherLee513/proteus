#include <proteus/gfx_rsx.h>

extern "C" int proteus_rsx_external_c_abi_link(void);

int main() {
    auto * volatile set_memory_budget = &proteus_gfx_rsx_set_memory_budget;
    auto * volatile get_memory_stats = &proteus_gfx_rsx_get_memory_stats;
    auto * volatile pipeline_create = &proteus_gfx_rsx_pipeline_create;
    auto * volatile pipeline_destroy = &proteus_gfx_rsx_pipeline_destroy;
    auto * volatile mesh_create = &proteus_gfx_rsx_mesh_create;
    auto * volatile mesh_destroy = &proteus_gfx_rsx_mesh_destroy;
    auto * volatile texture_create = &proteus_gfx_rsx_texture_create_rgba8;
    auto * volatile texture_destroy = &proteus_gfx_rsx_texture_destroy;
    auto * volatile texture_memory_bytes = &proteus_gfx_rsx_texture_memory_bytes;
    auto * volatile set_state = &proteus_gfx_rsx_set_render_state;
    auto * volatile draw_mesh = &proteus_gfx_rsx_draw_mesh;
    auto * volatile draw_textured = &proteus_gfx_rsx_draw_mesh_textured;
    auto * volatile memory_bytes = &proteus_gfx_rsx_mesh_memory_bytes;
    auto * volatile render_target_create = &proteus_gfx_rsx_render_target_create;
    auto * volatile render_target_destroy = &proteus_gfx_rsx_render_target_destroy;
    auto * volatile render_target_begin = &proteus_gfx_rsx_render_target_begin;
    auto * volatile render_target_begin_clear = &proteus_gfx_rsx_render_target_begin_clear;
    auto * volatile render_target_end = &proteus_gfx_rsx_render_target_end;
    auto * volatile render_target_texture = &proteus_gfx_rsx_render_target_texture;
    auto * volatile render_target_memory = &proteus_gfx_rsx_render_target_memory_bytes;
    auto * volatile draw_mvp = &proteus_gfx_rsx_draw_mesh_mvp;
    auto * volatile draw_textured_mvp = &proteus_gfx_rsx_draw_mesh_textured_mvp;
    return !set_memory_budget || !get_memory_stats || !pipeline_create ||
           !pipeline_destroy || !mesh_create || !mesh_destroy || !texture_create ||
           !texture_destroy || !texture_memory_bytes || !set_state || !draw_mesh ||
           !draw_textured || !memory_bytes || !render_target_create ||
           !render_target_destroy || !render_target_begin ||
           !render_target_begin_clear || !render_target_end ||
           !render_target_texture || !render_target_memory || !draw_mvp ||
           !draw_textured_mvp || !proteus_rsx_external_c_abi_link();
}
