#include <proteus/gfx_gx.h>

int main() {
    const auto set_scissor = &proteus_gfx_gx_set_scissor;
    const ProteusGfxVertex2D vertices[] = {
        {0.0f, 0.0f, 0.0f, 0.0f, {255, 0, 0, 255}},
        {64.0f, 0.0f, 0.0f, 0.0f, {0, 255, 0, 255}},
        {32.0f, 64.0f, 0.0f, 0.0f, {0, 0, 255, 255}},
    };
    const uint32_t indices[] = {0, 1, 2};
    const uint8_t pixel[] = {255, 255, 255, 255};
    ProteusGfxGxTexture *texture = nullptr;
    (void)proteus_gfx_gx_texture_create_rgba8(
        pixel, 1, 1, 0, PROTEUS_GFX_GX_FILTER_NEAREST, &texture);
    (void)proteus_gfx_gx_texture_update_rgba8(texture, pixel, 0);
    (void)proteus_gfx_gx_draw_triangles_2d_textured(
        640, 480, vertices, 3, indices, 3, texture);
    proteus_gfx_gx_texture_destroy(texture);
    const auto clip_result = set_scissor(640, 480, 0, 0, 640, 480);
    return clip_result == PROTEUS_GFX_GX_OK
        ? proteus_gfx_gx_draw_triangles_2d(640, 480, vertices, 3, indices, 3)
        : clip_result;
}
