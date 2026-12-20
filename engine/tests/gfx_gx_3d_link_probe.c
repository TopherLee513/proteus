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
    const uint8_t pixel[] = {255, 255, 255, 255};
    ProteusGfxGxTexture *texture = 0;
    uint64_t texture_bytes = 0;
    (void)proteus_gfx_gx_texture_create_rgba8(
        pixel, 1, 1, 0, PROTEUS_GFX_GX_FILTER_NEAREST, &texture);
    (void)proteus_gfx_gx_texture_update_rgba8(texture, pixel, 0);
    (void)proteus_gfx_gx_texture_memory_bytes(texture, &texture_bytes);
    (void)proteus_gfx_gx_draw_triangles_3d_textured(
        640, 480, vertices, 3, indices, 3, position, projection, texture);
    (void)proteus_gfx_gx_texture_destroy(texture);
    const ProteusGfxGxResult clip = proteus_gfx_gx_set_scissor(640, 480, -8, 0, 640, 480);
    if (clip != PROTEUS_GFX_GX_OK) return clip;
    return proteus_gfx_gx_draw_triangles_3d(
        640, 480, vertices, 3, indices, 3, position, projection);
}
