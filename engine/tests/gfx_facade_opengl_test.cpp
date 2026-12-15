#define GL_GLEXT_PROTOTYPES
#include <SDL.h>
#include <SDL_opengl.h>

#include <proteus/gfx.h>

#include <cstdint>
#include <cstdlib>
#include <iostream>

static bool expect_rgb(int x, int y, uint8_t r, uint8_t g, uint8_t b, const char *label) {
    uint8_t pixel[4]{};
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    if (pixel[0] >= r && pixel[1] >= g && pixel[2] >= b) return true;
    std::cerr << label << ": got " << static_cast<int>(pixel[0]) << ','
              << static_cast<int>(pixel[1]) << ',' << static_cast<int>(pixel[2]) << '\n';
    return false;
}

int main() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return EXIT_FAILURE;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_Window *window = SDL_CreateWindow("Proteus facade GL probe", 0, 0, 64, 64,
        SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    ProteusGfxDevice *device = nullptr;
    if (!window || proteus_gfx_create_opengl(window, &device) != PROTEUS_GFX_OK) {
        std::cerr << "OpenGL facade initialization failed: " << SDL_GetError() << '\n';
        if (window) SDL_DestroyWindow(window);
        SDL_Quit();
        return EXIT_FAILURE;
    }

    ProteusGfxCapabilitiesV1 capabilities{};
    capabilities.struct_size = sizeof(capabilities);
    const uint64_t expected = PROTEUS_GFX_CAP_RGBA8_TEXTURES |
        PROTEUS_GFX_CAP_COLORED_TRIANGLES_2D | PROTEUS_GFX_CAP_TEXTURED_TRIANGLES_2D |
        PROTEUS_GFX_CAP_MVP_TRIANGLES_3D | PROTEUS_GFX_CAP_ALPHA_BLEND |
        PROTEUS_GFX_CAP_PRESENT | PROTEUS_GFX_CAP_DEPTH_TEST | PROTEUS_GFX_CAP_STATIC_MESHES |
        PROTEUS_GFX_CAP_RENDER_TARGETS;
    bool ok = proteus_gfx_get_capabilities_v1(device, &capabilities) == PROTEUS_GFX_OK &&
        capabilities.backend == PROTEUS_GFX_BACKEND_ID_OPENGL33 &&
        capabilities.width >= 64 && capabilities.height >= 64 && capabilities.supported == expected &&
        (capabilities.unsupported & PROTEUS_GFX_CAP_PROGRAMMABLE_PIPELINES) != 0 &&
        proteus_gfx_wait_idle(device) == PROTEUS_GFX_UNSUPPORTED;

    const uint8_t clear[] = {0, 0, 0, 255};
    const uint8_t green[] = {0, 255, 0, 255};
    void *texture = nullptr;
    ok = ok && proteus_gfx_texture_create_rgba8(device, green, 1, 1, 4, &texture) == PROTEUS_GFX_OK;
    const ProteusGfxVertex2D quad[] = {
        {2, 2, 0, 0, {255, 255, 255, 255}}, {20, 2, 1, 0, {255, 255, 255, 255}},
        {20, 20, 1, 1, {255, 255, 255, 255}}, {2, 20, 0, 1, {255, 255, 255, 255}}
    };
    const uint32_t quad_indices[] = {0, 1, 2, 0, 2, 3};
    ProteusGfxMesh *mesh_2d = nullptr;
    ok = ok && proteus_gfx_mesh_create_2d(device, quad, 4, quad_indices, 6, &mesh_2d) == PROTEUS_GFX_OK;
    ok = ok && proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
        proteus_gfx_draw_mesh_2d(device, mesh_2d, texture) == PROTEUS_GFX_OK;
    glFinish();
    ok = ok && expect_rgb(10, 54, 0, 200, 0, "Facade GL textured mesh did not render");

    const uint32_t triangle_indices[] = {0, 1, 2};
    ProteusGfxVertex3D triangle_3d[] = {
        {-0.5f, -0.5f, 0.5f, 0, 0, {255, 0, 0, 255}},
        { 0.5f, -0.5f, 0.5f, 0, 0, {255, 0, 0, 255}},
        { 0.0f,  0.5f, 0.5f, 0, 0, {255, 0, 0, 255}}
    };
    ProteusGfxMesh *mesh_3d = nullptr;
    const float identity[] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    ok = ok && proteus_gfx_mesh_create_3d(device, triangle_3d, 3, triangle_indices, 3, &mesh_3d) == PROTEUS_GFX_OK &&
        proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
        proteus_gfx_draw_mesh_3d(device, mesh_3d, nullptr, identity) == PROTEUS_GFX_OK;
    for (auto &vertex : triangle_3d) {
        vertex.z = -0.5f;
        vertex.rgba[0] = 0;
        vertex.rgba[1] = 255;
    }
    ok = ok && proteus_gfx_mesh_update_3d(device, mesh_3d, triangle_3d, 3,
        triangle_indices, 3) == PROTEUS_GFX_OK &&
        proteus_gfx_draw_mesh_3d(device, mesh_3d, nullptr, identity) == PROTEUS_GFX_OK;
    for (auto &vertex : triangle_3d) {
        vertex.z = 0.5f;
        vertex.rgba[0] = 255;
        vertex.rgba[1] = 0;
    }
    ok = ok && proteus_gfx_mesh_update_3d(device, mesh_3d, triangle_3d, 3,
        triangle_indices, 3) == PROTEUS_GFX_OK &&
        proteus_gfx_draw_mesh_3d(device, mesh_3d, nullptr, identity) == PROTEUS_GFX_OK;
    glFinish();
    ok = ok && expect_rgb(32, 32, 0, 200, 0, "Facade GL profile did not depth-test the near mesh");

    void *target = nullptr;
    const ProteusGfxVertex2D target_quad[] = {
        {24, 24, 0, 0, {255, 255, 255, 255}}, {48, 24, 1, 0, {255, 255, 255, 255}},
        {48, 48, 1, 1, {255, 255, 255, 255}}, {24, 48, 0, 1, {255, 255, 255, 255}}
    };
    ProteusGfxMesh *target_mesh = nullptr;
    ok = ok && proteus_gfx_render_target_create_rgba8(device, 16, 16, &target) == PROTEUS_GFX_OK &&
        proteus_gfx_mesh_create_2d(device, target_quad, 4, quad_indices, 6,
            &target_mesh) == PROTEUS_GFX_OK &&
        proteus_gfx_render_target_begin(device, target) == PROTEUS_GFX_OK &&
        proteus_gfx_render_target_begin(device, target) == PROTEUS_GFX_UNSUPPORTED &&
        proteus_gfx_draw_mesh_2d(device, target_mesh, target) == PROTEUS_GFX_INVALID_ARGUMENT &&
        proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
        proteus_gfx_draw_mesh_3d(device, mesh_3d, nullptr, identity) == PROTEUS_GFX_OK;
    for (auto &vertex : triangle_3d) {
        vertex.z = -0.5f;
        vertex.rgba[0] = 0;
        vertex.rgba[1] = 255;
    }
    ok = ok && proteus_gfx_mesh_update_3d(device, mesh_3d, triangle_3d, 3,
        triangle_indices, 3) == PROTEUS_GFX_OK &&
        proteus_gfx_draw_mesh_3d(device, mesh_3d, nullptr, identity) == PROTEUS_GFX_OK;
    for (auto &vertex : triangle_3d) {
        vertex.z = 0.5f;
        vertex.rgba[0] = 255;
        vertex.rgba[1] = 0;
    }
    ok = ok && proteus_gfx_mesh_update_3d(device, mesh_3d, triangle_3d, 3,
        triangle_indices, 3) == PROTEUS_GFX_OK &&
        proteus_gfx_draw_mesh_3d(device, mesh_3d, nullptr, identity) == PROTEUS_GFX_OK &&
        proteus_gfx_render_target_end(device) == PROTEUS_GFX_OK &&
        proteus_gfx_draw_mesh_2d(device, target_mesh, target) == PROTEUS_GFX_OK;
    glFinish();
    ok = ok && expect_rgb(32, 32, 0, 200, 0,
        "OpenGL depth-tested render target did not sample the near mesh");

    ok = ok && proteus_gfx_present(device) == PROTEUS_GFX_OK;
    proteus_gfx_mesh_destroy(device, target_mesh);
    proteus_gfx_mesh_destroy(device, mesh_2d);
    proteus_gfx_mesh_destroy(device, mesh_3d);
    proteus_gfx_render_target_destroy(device, target);
    proteus_gfx_texture_destroy(device, texture);
    proteus_gfx_destroy(device);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
