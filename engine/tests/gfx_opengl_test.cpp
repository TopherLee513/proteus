#define GL_GLEXT_PROTOTYPES
#include <SDL.h>
#include <SDL_opengl.h>
#include <proteus/gfx_opengl.h>

#include <cstdio>
#include <cstdint>

namespace {
bool expect_pixel(int x, int y, uint8_t r, uint8_t g, uint8_t b, const char *message) {
    uint8_t pixel[4]{};
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    if (pixel[0] >= r && pixel[1] >= g && pixel[2] >= b) return true;
    std::fprintf(stderr, "%s: got rgba(%u,%u,%u,%u)\n", message,
                 pixel[0], pixel[1], pixel[2], pixel[3]);
    return false;
}

bool expect_rgba(int x, int y, const uint8_t expected[4], uint8_t tolerance,
                 const char *message) {
    uint8_t pixel[4]{};
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    for (int channel = 0; channel < 4; ++channel) {
        const int delta = static_cast<int>(pixel[channel]) - expected[channel];
        if (delta < -tolerance || delta > tolerance) {
            std::fprintf(stderr, "%s: got rgba(%u,%u,%u,%u)\n", message,
                         pixel[0], pixel[1], pixel[2], pixel[3]);
            return false;
        }
    }
    return true;
}
}

int main() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "SDL video init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_Window *window = SDL_CreateWindow("Proteus OpenGL probe", 0, 0, 64, 64,
                                          SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window) {
        std::fprintf(stderr, "OpenGL window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    ProteusGfxOpenGL *renderer = nullptr;
    if (proteus_gfx_opengl_create(window, &renderer) != PROTEUS_GFX_OPENGL_OK) {
        std::fprintf(stderr, "OpenGL renderer creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    const uint8_t green[] = {0, 255, 0, 255};
    void *texture = nullptr;
    bool ok = proteus_gfx_opengl_create_texture_rgba8(renderer, green, 1, 1, 4, &texture) == PROTEUS_GFX_OPENGL_OK;
    ok = ok && proteus_gfx_opengl_clear(renderer, 0, 0, 0, 1, 1) == PROTEUS_GFX_OPENGL_OK;

    const ProteusGfxVertex2D triangle[] = {
        {8, 8, 0, 0, {255, 0, 0, 255}},
        {56, 8, 0, 0, {255, 0, 0, 255}},
        {32, 56, 0, 0, {255, 0, 0, 255}},
    };
    const uint32_t triangle_indices[] = {0, 1, 2};
    ok = ok && proteus_gfx_opengl_draw_triangles_2d(renderer, 64, 64, nullptr,
        triangle, 3, triangle_indices, 3, 0) == PROTEUS_GFX_OPENGL_OK;

    const ProteusGfxVertex2D quad[] = {
        {2, 2, 0, 0, {255, 255, 255, 255}}, {20, 2, 1, 0, {255, 255, 255, 255}},
        {20, 20, 1, 1, {255, 255, 255, 255}}, {2, 20, 0, 1, {255, 255, 255, 255}},
    };
    const uint32_t quad_indices[] = {0, 1, 2, 0, 2, 3};
    ok = ok && proteus_gfx_opengl_draw_triangles_2d(renderer, 64, 64, texture,
        quad, 4, quad_indices, 6, 0) == PROTEUS_GFX_OPENGL_OK;
    glFinish();
    ok = ok && expect_pixel(32, 32, 200, 0, 0, "Colored 2D triangle did not render red");
    ok = ok && expect_pixel(10, 54, 0, 200, 0, "Textured 2D triangles did not render green");

    const ProteusGfxVertex3D triangle3d[] = {
        {-0.5f, -0.5f, 0, 0, 0, {0, 0, 255, 255}},
        { 0.5f, -0.5f, 0, 0, 0, {0, 0, 255, 255}},
        { 0.0f,  0.5f, 0, 0, 0, {0, 0, 255, 255}},
    };
    const float identity[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    ok = ok && proteus_gfx_opengl_draw_triangles_3d(renderer, nullptr, triangle3d,
        3, triangle_indices, 3, identity, 0) == PROTEUS_GFX_OPENGL_OK;
    glFinish();
    ok = ok && expect_pixel(32, 32, 0, 0, 200, "3D MVP triangle did not render blue");

    // Verify the 3D path uses a depth buffer: a nearer green triangle drawn
    // after a farther red triangle wins, and a later far draw cannot cover it.
    const ProteusGfxVertex3D far_triangle[] = {
        {-0.5f, -0.5f, 0.5f, 0, 0, {255, 0, 0, 255}},
        { 0.5f, -0.5f, 0.5f, 0, 0, {255, 0, 0, 255}},
        { 0.0f,  0.5f, 0.5f, 0, 0, {255, 0, 0, 255}},
    };
    const ProteusGfxVertex3D near_triangle[] = {
        {-0.5f, -0.5f, -0.5f, 0, 0, {0, 255, 0, 255}},
        { 0.5f, -0.5f, -0.5f, 0, 0, {0, 255, 0, 255}},
        { 0.0f,  0.5f, -0.5f, 0, 0, {0, 255, 0, 255}},
    };
    ok = ok && proteus_gfx_opengl_clear(renderer, 0, 0, 0, 1, 1) == PROTEUS_GFX_OPENGL_OK;
    ok = ok && proteus_gfx_opengl_draw_triangles_3d(renderer, nullptr, far_triangle,
        3, triangle_indices, 3, identity, 0) == PROTEUS_GFX_OPENGL_OK;
    ok = ok && proteus_gfx_opengl_draw_triangles_3d(renderer, nullptr, near_triangle,
        3, triangle_indices, 3, identity, 0) == PROTEUS_GFX_OPENGL_OK;
    ok = ok && proteus_gfx_opengl_draw_triangles_3d(renderer, nullptr, far_triangle,
        3, triangle_indices, 3, identity, 0) == PROTEUS_GFX_OPENGL_OK;
    glFinish();
    ok = ok && expect_pixel(32, 32, 0, 200, 0,
                            "Depth test allowed far geometry to overwrite near geometry");

    // Alpha is explicit per draw. A half-red quad over opaque blue should
    // produce a roughly half-red, half-blue pixel on the reference backend.
    proteus_gfx_opengl_destroy_texture(renderer, texture);
    texture = nullptr;
    const uint8_t white[] = {255, 255, 255, 255};
    ok = ok && proteus_gfx_opengl_create_texture_rgba8(renderer, white, 1, 1, 4,
                                                        &texture) == PROTEUS_GFX_OPENGL_OK;
    const ProteusGfxVertex2D blended_quad[] = {
        {2, 2, 0, 0, {255, 0, 0, 128}}, {20, 2, 1, 0, {255, 0, 0, 128}},
        {20, 20, 1, 1, {255, 0, 0, 128}}, {2, 20, 0, 1, {255, 0, 0, 128}},
    };
    ok = ok && proteus_gfx_opengl_clear(renderer, 0, 0, 1, 1, 1) == PROTEUS_GFX_OPENGL_OK;
    ok = ok && proteus_gfx_opengl_draw_triangles_2d(renderer, 64, 64, texture,
        blended_quad, 4, quad_indices, 6, PROTEUS_GFX_OPENGL_BLEND) == PROTEUS_GFX_OPENGL_OK;
    glFinish();
    // SDL's default hidden window framebuffer may expose an opaque alpha
    // channel, so assert the composited RGB channels and treat alpha as 255.
    const uint8_t purple[4] = {128, 0, 127, 255};
    ok = ok && expect_rgba(10, 54, purple, 2,
                           "Alpha blend did not combine the texture and vertex alpha");

    // Reject out-of-range indices at the API boundary rather than passing
    // malformed geometry to the driver.
    const uint32_t invalid_indices[] = {0, 1, 3};
    ok = ok && proteus_gfx_opengl_draw_triangles_2d(renderer, 64, 64, nullptr,
        triangle, 3, invalid_indices, 3, 0) == PROTEUS_GFX_OPENGL_INVALID_ARGUMENT;

    if (texture) proteus_gfx_opengl_destroy_texture(renderer, texture);
    proteus_gfx_opengl_destroy(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return ok ? 0 : 1;
}
