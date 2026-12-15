#include <proteus/scene_gltf_renderer.hpp>

#include <SDL.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
}

int main() {
    SDL_Surface* surface = nullptr;
    SDL_Renderer* native_renderer = nullptr;
    ProteusGfxDevice* device = nullptr;
    try {
        require(SDL_Init(0) == 0, SDL_GetError());
        surface = SDL_CreateRGBSurfaceWithFormat(0, 128, 128, 32, SDL_PIXELFORMAT_RGBA32);
        require(surface != nullptr, SDL_GetError());
        native_renderer = SDL_CreateSoftwareRenderer(surface);
        require(native_renderer != nullptr, SDL_GetError());
        require(proteus_gfx_create_sdl2(native_renderer, &device) == PROTEUS_GFX_OK,
            "Could not create the Proteus SDL2 graphics device");

        proteus::Node root("Scene");
        auto instance = std::make_unique<proteus::MeshInstance3D>("SampleMesh");
        instance->mesh_path = PROTEUS_TEST_GLTF_PATH;
        instance->transform.origin = {0.15f, 0.0f, 0.0f};
        root.add_child(std::move(instance));

        proteus::SceneGltfRenderer renderer(device);
        proteus::Node no_camera("NoCamera");
        std::string error;
        require(!renderer.draw(no_camera, error) && error.find("Camera3D") != std::string::npos,
            "Automatic scene draw did not diagnose a missing Camera3D");
        auto camera = std::make_unique<proteus::Camera3D>("MainCamera");
        camera->transform.origin.z = 2.0f;
        root.add_child(std::move(camera));
        const std::array<float, 16> identity{
            1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
        const uint8_t clear[4]{0, 0, 0, 255};
        require(proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK,
            "Could not clear the software graphics target");
        require(renderer.draw(root, identity.data(), error), error.c_str());
        SDL_RenderPresent(native_renderer);

        std::vector<uint8_t> pixels(static_cast<std::size_t>(surface->w * surface->h * 4));
        require(SDL_RenderReadPixels(native_renderer, nullptr, SDL_PIXELFORMAT_RGBA32,
                pixels.data(), surface->w * 4) == 0, SDL_GetError());
        std::size_t changed = 0;
        for (std::size_t i = 0; i < pixels.size(); i += 4)
            if (pixels[i] || pixels[i + 1] || pixels[i + 2]) ++changed;
        require(changed > 500, "Scene glTF renderer did not rasterize the textured mesh");

        require(proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK,
            "Could not clear before camera-driven rendering");
        require(renderer.draw(root, error), error.c_str());
        SDL_RenderPresent(native_renderer);
        std::fill(pixels.begin(), pixels.end(), 0);
        require(SDL_RenderReadPixels(native_renderer, nullptr, SDL_PIXELFORMAT_RGBA32,
                pixels.data(), surface->w * 4) == 0, SDL_GetError());
        changed = 0;
        for (std::size_t i = 0; i < pixels.size(); i += 4)
            if (pixels[i] || pixels[i + 1] || pixels[i + 2]) ++changed;
        require(changed > 500, "Camera-driven glTF scene rendering produced no visible geometry");
        const auto close_camera_pixels = pixels;
        auto* main_camera = dynamic_cast<proteus::Camera3D*>(root.children().back().get());
        require(main_camera != nullptr, "Scene fixture lost its Camera3D node");
        main_camera->transform.origin.z = 4.0f;
        require(proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
                renderer.draw(root, error), error.c_str());
        SDL_RenderPresent(native_renderer);
        require(SDL_RenderReadPixels(native_renderer, nullptr, SDL_PIXELFORMAT_RGBA32,
                pixels.data(), surface->w * 4) == 0, SDL_GetError());
        require(pixels != close_camera_pixels,
            "Camera3D transform did not change the projected glTF output");

        renderer.clear();
        proteus_gfx_destroy(device);
        device = nullptr;
        SDL_DestroyRenderer(native_renderer);
        native_renderer = nullptr;
        SDL_FreeSurface(surface);
        surface = nullptr;
        SDL_Quit();
        return 0;
    } catch (const std::exception& exception) {
        std::fprintf(stderr, "%s\n", exception.what());
        if (device) proteus_gfx_destroy(device);
        if (native_renderer) SDL_DestroyRenderer(native_renderer);
        if (surface) SDL_FreeSurface(surface);
        SDL_Quit();
        return 1;
    }
}
