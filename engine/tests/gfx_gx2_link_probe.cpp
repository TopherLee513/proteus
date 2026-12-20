#include <proteus/gfx_gx2.h>

int main() {
    const auto render_target_create = &proteus_gfx_gx2_render_target_create;
    const auto render_target_destroy = &proteus_gfx_gx2_render_target_destroy;
    const auto render_target_begin = &proteus_gfx_gx2_render_target_begin;
    const auto render_target_end = &proteus_gfx_gx2_render_target_end;
    const auto render_target_texture = &proteus_gfx_gx2_render_target_texture;
    const auto render_target_memory = &proteus_gfx_gx2_render_target_memory_bytes;
    const auto wiiu_display_size = &proteus_gfx_gx2_wiiu_display_size;
    const auto wiiu_begin_frame = &proteus_gfx_gx2_wiiu_begin_frame;
    const auto wiiu_begin_display = &proteus_gfx_gx2_wiiu_begin_display;
    const auto wiiu_end_display = &proteus_gfx_gx2_wiiu_end_display;
    const auto wiiu_end_frame = &proteus_gfx_gx2_wiiu_end_frame;
    const auto state = proteus_gfx_gx2_set_render_state(nullptr);
    ProteusGfxVertex3D vertices[3]{};
    const uint32_t indices[3] = {0, 1, 2};
    // The target is compile/link-only. If deliberately run on a host, both
    // calls return invalid-argument before touching any GX2 function.
    const auto prepare = proteus_gfx_gx2_prepare_color_shader(nullptr);
    const auto prepare_textured = proteus_gfx_gx2_prepare_textured_shader(nullptr);
    const auto prepare_mvp = proteus_gfx_gx2_prepare_mvp_color_shader(nullptr);
    const auto prepare_mvp_textured = proteus_gfx_gx2_prepare_mvp_textured_shader(nullptr);
    const auto draw = proteus_gfx_gx2_draw_triangles_clip(
        nullptr, vertices, 3, indices, 3);
    ProteusGfxGx2Mesh *mesh = nullptr;
    const auto create = proteus_gfx_gx2_mesh_create(nullptr, 0, nullptr, 0, &mesh);
    const auto memory = proteus_gfx_gx2_mesh_memory_bytes(nullptr, nullptr);
    const auto draw_mesh = proteus_gfx_gx2_draw_mesh_clip(nullptr, nullptr);
    ProteusGfxGx2Texture *texture = nullptr;
    const auto create_texture = proteus_gfx_gx2_texture_create_rgba8(nullptr, 0, 0, 0, &texture);
    const auto update_texture = proteus_gfx_gx2_texture_update_rgba8(texture, nullptr, 0, 0, 0);
    const auto draw_textured = proteus_gfx_gx2_draw_mesh_textured_clip(nullptr, nullptr, nullptr);
    const auto draw_textured_range = proteus_gfx_gx2_draw_mesh_textured_clip_range(
        nullptr, nullptr, nullptr, 0, 3);
    const auto draw_mvp = proteus_gfx_gx2_draw_mesh_mvp(nullptr, nullptr, nullptr);
    const auto draw_mvp_textured = proteus_gfx_gx2_draw_mesh_textured_mvp(
        nullptr, nullptr, nullptr, nullptr);
    const auto texture_memory = proteus_gfx_gx2_texture_memory_bytes(nullptr, nullptr);
    proteus_gfx_gx2_texture_destroy(nullptr);
    proteus_gfx_gx2_mesh_destroy(nullptr);
    return !(render_target_create && render_target_destroy && render_target_begin &&
           render_target_end && render_target_texture && render_target_memory &&
           wiiu_display_size && wiiu_begin_frame && wiiu_begin_display &&
           wiiu_end_display && wiiu_end_frame) ||
           static_cast<int>(state) + static_cast<int>(prepare) + static_cast<int>(prepare_textured) +
           static_cast<int>(prepare_mvp) + static_cast<int>(prepare_mvp_textured) +
           static_cast<int>(draw) + static_cast<int>(create) + static_cast<int>(memory) +
           static_cast<int>(draw_mesh) + static_cast<int>(create_texture) +
           static_cast<int>(update_texture) +
           static_cast<int>(draw_textured) + static_cast<int>(draw_mvp) +
           static_cast<int>(draw_textured_range) + static_cast<int>(draw_mvp_textured) +
           static_cast<int>(texture_memory);
}
