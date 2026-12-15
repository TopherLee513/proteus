#include <proteus/gfx_gx.h>

int main() {
    const ProteusGfxVertex2D vertices[] = {
        {0.0f, 0.0f, 0.0f, 0.0f, {255, 0, 0, 255}},
        {64.0f, 0.0f, 0.0f, 0.0f, {0, 255, 0, 255}},
        {32.0f, 64.0f, 0.0f, 0.0f, {0, 0, 255, 255}},
    };
    const uint32_t indices[] = {0, 1, 2};
    return proteus_gfx_gx_draw_triangles_2d(640, 480, vertices, 3, indices, 3);
}
