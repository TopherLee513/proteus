#include <proteus/gfx_gx.h>

int main(void) {
    const ProteusGfxVertex3D vertices[] = {
        {-1.0f, -1.0f, -2.0f, 0.0f, 0.0f, {255, 0, 0, 255}},
        { 1.0f, -1.0f, -2.0f, 1.0f, 0.0f, {0, 255, 0, 255}},
        { 0.0f,  1.0f, -2.0f, 0.5f, 1.0f, {0, 0, 255, 255}},
    };
    const uint32_t indices[] = {0, 1, 2};
    const float position[12] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
    };
    const float projection[16] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, -1,
        0, 0, -1, 0,
    };
    return proteus_gfx_gx_draw_triangles_3d(
        640, 480, vertices, 3, indices, 3, position, projection);
}
