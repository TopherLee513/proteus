#include <proteus/gfx_gx2.h>

int main() {
    ProteusGfxVertex3D vertices[3]{};
    const uint32_t indices[3] = {0, 1, 2};
    // The target is compile/link-only. If deliberately run on a host, both
    // calls return invalid-argument before touching any GX2 function.
    const auto prepare = proteus_gfx_gx2_prepare_color_shader(nullptr);
    const auto draw = proteus_gfx_gx2_draw_triangles_clip(
        nullptr, vertices, 3, indices, 3);
    ProteusGfxGx2Mesh *mesh = nullptr;
    const auto create = proteus_gfx_gx2_mesh_create(nullptr, 0, nullptr, 0, &mesh);
    const auto memory = proteus_gfx_gx2_mesh_memory_bytes(nullptr, nullptr);
    const auto draw_mesh = proteus_gfx_gx2_draw_mesh_clip(nullptr, nullptr);
    proteus_gfx_gx2_mesh_destroy(nullptr);
    return static_cast<int>(prepare) + static_cast<int>(draw) + static_cast<int>(create) +
           static_cast<int>(memory) + static_cast<int>(draw_mesh);
}
