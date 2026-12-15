#include <proteus/scene_gltf_renderer.hpp>

#include <SDL.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

std::string make_tinted_model(const std::filesystem::path& directory,
                              const char* name, const char* rgba) {
    std::ifstream input(PROTEUS_TEST_GLTF_PATH, std::ios::binary);
    std::string json((std::istreambuf_iterator<char>(input)), {});
    const auto material = json.find("\"baseColorFactor\"");
    const auto begin = json.find('[', material);
    const auto end = json.find(']', begin);
    if (material == std::string::npos || begin == std::string::npos || end == std::string::npos)
        throw std::runtime_error("Could not locate glTF baseColorFactor in test fixture");
    json.replace(begin, end - begin + 1, rgba);
    const auto path = directory / name;
    std::ofstream output(path, std::ios::binary);
    output << json;
    if (!output) throw std::runtime_error("Could not write tinted glTF test fixture");
    return path.string();
}

std::string base64_encode(const std::vector<uint8_t>& bytes) {
    static constexpr char alphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string encoded;
    encoded.reserve((bytes.size() + 2) / 3 * 4);
    for (std::size_t i = 0; i < bytes.size(); i += 3) {
        const uint32_t a = bytes[i];
        const uint32_t b = i + 1 < bytes.size() ? bytes[i + 1] : 0;
        const uint32_t c = i + 2 < bytes.size() ? bytes[i + 2] : 0;
        const uint32_t packed = (a << 16) | (b << 8) | c;
        encoded.push_back(alphabet[(packed >> 18) & 63]);
        encoded.push_back(alphabet[(packed >> 12) & 63]);
        encoded.push_back(i + 1 < bytes.size() ? alphabet[(packed >> 6) & 63] : '=');
        encoded.push_back(i + 2 < bytes.size() ? alphabet[packed & 63] : '=');
    }
    return encoded;
}

std::vector<uint8_t> base64_decode(const std::string& encoded) {
    auto value = [](unsigned char ch) -> int {
        if (ch >= 'A' && ch <= 'Z') return ch - 'A';
        if (ch >= 'a' && ch <= 'z') return ch - 'a' + 26;
        if (ch >= '0' && ch <= '9') return ch - '0' + 52;
        if (ch == '+') return 62;
        if (ch == '/') return 63;
        return -1;
    };
    std::vector<uint8_t> bytes;
    uint32_t bits = 0;
    int bit_count = 0;
    for (const unsigned char ch : encoded) {
        if (ch == '=') break;
        const int digit = value(ch);
        if (digit < 0) throw std::runtime_error("Invalid base64 in test fixture");
        bits = (bits << 6) | static_cast<uint32_t>(digit);
        bit_count += 6;
        if (bit_count >= 8) {
            bit_count -= 8;
            bytes.push_back(static_cast<uint8_t>((bits >> bit_count) & 0xff));
        }
    }
    return bytes;
}

std::vector<uint8_t> read_bytes(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

std::string write_embedded_model(const std::filesystem::path& directory,
                                 const std::vector<uint8_t>& image_bytes,
                                 bool use_buffer_view) {
    std::ifstream input(PROTEUS_TEST_GLTF_PATH, std::ios::binary);
    std::string json((std::istreambuf_iterator<char>(input)), {});
    if (!use_buffer_view) {
        const std::string external = "\"uri\": \"mascot.png\"";
        const auto uri = json.find(external);
        if (uri == std::string::npos) throw std::runtime_error("Could not locate glTF image URI");
        const auto embedded = "\"uri\": \"data:image/png;base64," + base64_encode(image_bytes) + "\"";
        json.replace(uri, external.size(), embedded);
    } else {
        const std::string prefix = "\"uri\": \"data:application/octet-stream;base64,";
        const auto begin = json.find(prefix);
        if (begin == std::string::npos) throw std::runtime_error("Could not locate glTF geometry buffer");
        const auto data_begin = begin + prefix.size();
        const auto data_end = json.find('"', data_begin);
        auto buffer = base64_decode(json.substr(data_begin, data_end - data_begin));
        buffer.resize(68, 0);
        buffer.insert(buffer.end(), image_bytes.begin(), image_bytes.end());
        json.replace(data_begin, data_end - data_begin,
            base64_encode(buffer));
        const auto byte_length = json.find("\"byteLength\": 66");
        if (byte_length == std::string::npos) throw std::runtime_error("Could not locate glTF buffer length");
        json.replace(byte_length, std::string("\"byteLength\": 66").size(),
            "\"byteLength\": " + std::to_string(buffer.size()));
        const std::string image_uri = "\"uri\": \"mascot.png\"";
        const auto uri = json.find(image_uri);
        if (uri == std::string::npos) throw std::runtime_error("Could not locate glTF image URI");
        json.replace(uri, image_uri.size(), "\"bufferView\": 3, \"mimeType\": \"image/png\"");
        const auto views_end = json.find("\n  ],\n  \"accessors\"");
        if (views_end == std::string::npos) throw std::runtime_error("Could not locate glTF buffer views");
        json.insert(views_end, ",\n    {\"buffer\":0,\"byteOffset\":68,\"byteLength\":" +
            std::to_string(image_bytes.size()) + "}");
    }
    const auto path = directory / (use_buffer_view ? "buffer-view-image.gltf" : "data-image.gltf");
    std::ofstream output(path, std::ios::binary);
    output << json;
    if (!output) throw std::runtime_error("Could not write embedded image glTF fixture");
    return path.string();
}

std::vector<uint8_t> render_pixels(SDL_Renderer* renderer, SDL_Surface* surface,
                                  ProteusGfxDevice* device,
                                  proteus::SceneGltfRenderer& scene_renderer,
                                  const proteus::Node& scene,
                                  const std::array<float, 16>& matrix) {
    const uint8_t clear[4]{0, 0, 0, 255};
    require(proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK,
        "Could not clear SDL depth-order test target");
    std::string error;
    require(scene_renderer.draw(scene, matrix.data(), error), error.c_str());
    SDL_RenderPresent(renderer);
    std::vector<uint8_t> pixels(static_cast<std::size_t>(surface->w * surface->h * 4));
    require(SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_RGBA32,
            pixels.data(), surface->w * 4) == 0, SDL_GetError());
    return pixels;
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
        auto* main_camera = camera.get();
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
        main_camera->transform.origin.z = 4.0f;
        require(proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
                renderer.draw(root, error), error.c_str());
        SDL_RenderPresent(native_renderer);
        require(SDL_RenderReadPixels(native_renderer, nullptr, SDL_PIXELFORMAT_RGBA32,
                pixels.data(), surface->w * 4) == 0, SDL_GetError());
        require(pixels != close_camera_pixels,
            "Camera3D transform did not change the projected glTF output");
        const auto far_camera_pixels = pixels;
        auto key_light = std::make_unique<proteus::DirectionalLight3D>("KeyLight");
        auto* key_light_ptr = key_light.get();
        key_light->transform.basis.rows[0].x = -1;
        key_light->transform.basis.rows[2].z = -1;
        root.add_child(std::move(key_light));
        require(proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
                renderer.draw(root, error), error.c_str());
        SDL_RenderPresent(native_renderer);
        require(SDL_RenderReadPixels(native_renderer, nullptr, SDL_PIXELFORMAT_RGBA32,
                pixels.data(), surface->w * 4) == 0, SDL_GetError());
        require(pixels != far_camera_pixels,
            "DirectionalLight3D did not change glTF vertex illumination");
        key_light_ptr->visible = false;
        require(proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
                renderer.draw(root, error), error.c_str());
        SDL_RenderPresent(native_renderer);
        require(SDL_RenderReadPixels(native_renderer, nullptr, SDL_PIXELFORMAT_RGBA32,
                pixels.data(), surface->w * 4) == 0, SDL_GetError());
        require(pixels == far_camera_pixels,
            "Disabling the scene light did not restore base mesh colors");
        key_light_ptr->visible = true;
        require(proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
                renderer.draw(root, error), error.c_str());
        SDL_RenderPresent(native_renderer);
        require(SDL_RenderReadPixels(native_renderer, nullptr, SDL_PIXELFORMAT_RGBA32,
                pixels.data(), surface->w * 4) == 0, SDL_GetError());
        const auto lit_perspective_pixels = pixels;
        main_camera->projection = proteus::Camera3DProjection::Orthographic;
        main_camera->orthographic_size = 2.0f;
        require(proteus_gfx_clear_rgba8(device, clear) == PROTEUS_GFX_OK &&
                renderer.draw(root, error), error.c_str());
        SDL_RenderPresent(native_renderer);
        require(SDL_RenderReadPixels(native_renderer, nullptr, SDL_PIXELFORMAT_RGBA32,
                pixels.data(), surface->w * 4) == 0, SDL_GetError());
        require(pixels != lit_perspective_pixels,
            "Orthographic Camera3D did not produce a distinct projected image");
        main_camera->orthographic_size = 0;
        require(!renderer.draw(root, error) && error.find("orthographic size") != std::string::npos,
            "Camera3D renderer accepted an invalid orthographic size");
        main_camera->projection = proteus::Camera3DProjection::Perspective;

        const auto fixture_dir = std::filesystem::temp_directory_path() /
            "proteus-sdl-depth-fallback";
        std::filesystem::remove_all(fixture_dir);
        std::filesystem::create_directories(fixture_dir);
        const auto source_image = std::filesystem::path(PROTEUS_TEST_GLTF_PATH).parent_path() /
            "mascot.png";
        std::filesystem::copy_file(source_image, fixture_dir / "mascot.png");
        const auto image_bytes = read_bytes(source_image);
        const auto data_uri_model = write_embedded_model(fixture_dir, image_bytes, false);
        const auto buffer_view_model = write_embedded_model(fixture_dir, image_bytes, true);
        for (const auto* embedded_model : {&data_uri_model, &buffer_view_model}) {
            proteus::Node embedded_scene("EmbeddedImageScene");
            auto embedded_instance = std::make_unique<proteus::MeshInstance3D>("EmbeddedImage");
            embedded_instance->mesh_path = *embedded_model;
            embedded_scene.add_child(std::move(embedded_instance));
            const auto embedded_pixels = render_pixels(native_renderer, surface, device,
                renderer, embedded_scene, identity);
            std::size_t embedded_changed = 0;
            for (std::size_t i = 0; i < embedded_pixels.size(); i += 4)
                if (embedded_pixels[i] || embedded_pixels[i + 1] || embedded_pixels[i + 2])
                    ++embedded_changed;
            require(embedded_changed > 500,
                "glTF embedded image did not render from data URI or buffer view");
        }
        const auto red_model = make_tinted_model(fixture_dir, "red.gltf", "[1,0,0,1]");
        const auto blue_model = make_tinted_model(fixture_dir, "blue.gltf", "[0,0,1,1]");
        proteus::Node near_only("NearOnly");
        auto near_blue = std::make_unique<proteus::MeshInstance3D>("NearBlue");
        near_blue->mesh_path = blue_model;
        near_blue->transform.origin.z = -0.5f;
        near_only.add_child(std::move(near_blue));
        proteus::Node overlapping("Overlapping");
        auto far_red = std::make_unique<proteus::MeshInstance3D>("FarRed");
        far_red->mesh_path = red_model;
        far_red->transform.origin.z = 0.5f;
        overlapping.add_child(std::move(far_red));
        auto near_blue_second = std::make_unique<proteus::MeshInstance3D>("NearBlue");
        near_blue_second->mesh_path = blue_model;
        near_blue_second->transform.origin.z = -0.5f;
        overlapping.add_child(std::move(near_blue_second));
        require(render_pixels(native_renderer, surface, device, renderer, near_only, identity) ==
                render_pixels(native_renderer, surface, device, renderer, overlapping, identity),
            "SDL glTF fallback did not submit nearer mesh instances after farther instances");
        renderer.clear();
        std::filesystem::remove_all(fixture_dir);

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
