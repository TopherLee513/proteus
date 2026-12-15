#include <proteus/gfx_gx2.h>

int main() {
    ProteusGfxVertex3D vertices[3]{};
    const uint32_t indices[3] = {0, 1, 2};
    // The target is compile/link-only. If deliberately run on a host, both
    // calls return invalid-argument before touching any GX2 function.
    const auto prepare = proteus_gfx_gx2_prepare_color_shader(nullptr);
    const auto draw = proteus_gfx_gx2_draw_triangles_clip(
        nullptr, vertices, 3, indices, 3);
    return static_cast<int>(prepare) + static_cast<int>(draw);
}
