#include <proteus/gfx_rsx.h>

int main() {
    ProteusGfxRsxPipeline *pipeline = nullptr;
    ProteusGfxRsxMesh *mesh = nullptr;
    const auto create = proteus_gfx_rsx_pipeline_create(nullptr, &pipeline);
    const auto mesh_create = proteus_gfx_rsx_mesh_create(nullptr, 0, nullptr, 0, &mesh);
    const auto state = proteus_gfx_rsx_set_render_state(nullptr, 0, 0, 1, 1, 0, 0);
    const auto draw = proteus_gfx_rsx_draw_mesh(nullptr, nullptr, nullptr);
    const auto bytes = proteus_gfx_rsx_mesh_memory_bytes(nullptr);
    proteus_gfx_rsx_mesh_destroy(nullptr);
    proteus_gfx_rsx_pipeline_destroy(nullptr);
    return static_cast<int>(create) + static_cast<int>(mesh_create) +
           static_cast<int>(state) + static_cast<int>(draw) + static_cast<int>(bytes);
}
