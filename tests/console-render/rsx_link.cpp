#include <proteus/gfx_rsx.h>

int main() {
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
    return !pipeline_create || !pipeline_destroy || !mesh_create || !mesh_destroy ||
           !texture_create || !texture_destroy || !texture_memory_bytes || !set_state ||
           !draw_mesh || !draw_textured || !memory_bytes;
}
