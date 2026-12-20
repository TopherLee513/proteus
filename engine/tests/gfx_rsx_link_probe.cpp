#include <proteus/gfx_rsx.h>

extern "C" int proteus_gfx_rsx_c_abi_probe(void);

int main() {
    const auto render_target_create = &proteus_gfx_rsx_render_target_create;
    const auto render_target_destroy = &proteus_gfx_rsx_render_target_destroy;
    const auto render_target_begin = &proteus_gfx_rsx_render_target_begin;
    const auto render_target_begin_clear = &proteus_gfx_rsx_render_target_begin_clear;
    const auto render_target_end = &proteus_gfx_rsx_render_target_end;
    const auto render_target_texture = &proteus_gfx_rsx_render_target_texture;
    const auto render_target_memory = &proteus_gfx_rsx_render_target_memory_bytes;
    const auto draw_mvp = &proteus_gfx_rsx_draw_mesh_mvp;
    const auto draw_textured_mvp = &proteus_gfx_rsx_draw_mesh_textured_mvp;
    const auto draw_range = &proteus_gfx_rsx_draw_mesh_range;
    const auto draw_textured_range = &proteus_gfx_rsx_draw_mesh_textured_range;
    const auto update_texture = &proteus_gfx_rsx_texture_update_rgba8;
    const auto split_state = &proteus_gfx_rsx_set_viewport_scissor;
    ProteusGfxRsxPipeline *pipeline = nullptr;
    ProteusGfxRsxMesh *mesh = nullptr;
    const auto create = proteus_gfx_rsx_pipeline_create(nullptr, &pipeline);
    const auto mesh_create = proteus_gfx_rsx_mesh_create(nullptr, 0, nullptr, 0, &mesh);
    const auto state = proteus_gfx_rsx_set_render_state(nullptr, 0, 0, 1, 1, 0, 0);
    const auto draw = proteus_gfx_rsx_draw_mesh(nullptr, nullptr, nullptr);
    const auto bytes = proteus_gfx_rsx_mesh_memory_bytes(nullptr);
    proteus_gfx_rsx_mesh_destroy(nullptr);
    proteus_gfx_rsx_pipeline_destroy(nullptr);
    return !(render_target_create && render_target_destroy && render_target_begin &&
           render_target_end && render_target_begin_clear && render_target_texture && render_target_memory &&
           draw_mvp && draw_textured_mvp && draw_range && draw_textured_range && update_texture && split_state &&
           proteus_gfx_rsx_c_abi_probe()) ||
           static_cast<int>(create) + static_cast<int>(mesh_create) +
           static_cast<int>(state) + static_cast<int>(draw) + static_cast<int>(bytes);
}
