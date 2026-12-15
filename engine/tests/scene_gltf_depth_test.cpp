#define GL_GLEXT_PROTOTYPES
#include <SDL.h>
#include <SDL_opengl.h>

#include <proteus/scene_gltf_renderer.hpp>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace {
constexpr const char* model_path = PROTEUS_TEST_GLTF_PATH;
const std::array<float, 16> identity{
    1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

bool render_scene(ProteusGfxDevice* device, proteus::SceneGltfRenderer& renderer,
                  const proteus::Node& root, std::vector<uint8_t>& pixels) {
    const uint8_t clear[4]{0, 0, 0, 255};
    if (proteus_gfx_clear_rgba8(device, clear) != PROTEUS_GFX_OK) return false;
    std::string error;
    if (!renderer.draw(root, identity.data(), error)) {
        std::fprintf(stderr, "Scene glTF draw failed: %s\n", error.c_str());
        return false;
    }
    glFinish();
    glReadPixels(0, 0, 96, 96, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    return glGetError() == GL_NO_ERROR;
}
}

int main() {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return EXIT_FAILURE;
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_Window* window = SDL_CreateWindow("Proteus glTF depth test", 0, 0, 96, 96,
        SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    ProteusGfxDevice* device = nullptr;
    bool success = window && proteus_gfx_create_opengl(window, &device) == PROTEUS_GFX_OK;
    if (!success) {
        std::fprintf(stderr, "Could not create depth-tested OpenGL device: %s\n", SDL_GetError());
        if (window) SDL_DestroyWindow(window);
        SDL_Quit();
        return EXIT_FAILURE;
    }

    proteus::SceneGltfRenderer renderer(device);
    proteus::Node front_only("FrontOnly");
    auto front = std::make_unique<proteus::MeshInstance3D>("Front");
    front->mesh_path = model_path;
    front->transform.origin.z = -0.5f;
    front_only.add_child(std::move(front));

    proteus::Node overlapping("Overlapping");
    auto back_first = std::make_unique<proteus::MeshInstance3D>("BackFirst");
    back_first->mesh_path = model_path;
    back_first->transform.origin.z = 0.5f;
    overlapping.add_child(std::move(back_first));
    auto front_second = std::make_unique<proteus::MeshInstance3D>("FrontSecond");
    front_second->mesh_path = model_path;
    front_second->transform.origin.z = -0.5f;
    overlapping.add_child(std::move(front_second));
    auto back_last = std::make_unique<proteus::MeshInstance3D>("BackLast");
    back_last->mesh_path = model_path;
    back_last->transform.origin.z = 0.5f;
    overlapping.add_child(std::move(back_last));

    std::vector<uint8_t> expected(96u * 96u * 4u);
    std::vector<uint8_t> actual(expected.size());
    success = render_scene(device, renderer, front_only, expected) &&
        render_scene(device, renderer, overlapping, actual) && expected == actual;
    if (!success) std::fprintf(stderr, "Scene glTF rendering did not preserve depth occlusion\n");

    renderer.clear();
    proteus_gfx_destroy(device);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
