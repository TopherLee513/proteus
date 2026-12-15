#include <proteus/gfx_vulkan.h>

#include <cstdint>
#include <cstdio>
#include <vector>

int main() {
    ProteusGfxVulkan *renderer = nullptr;
    if (proteus_gfx_vulkan_create(32, 32, 3, 3, &renderer) != PROTEUS_GFX_VULKAN_OK ||
        !renderer || !proteus_gfx_vulkan_device_name(renderer)) {
        std::fprintf(stderr, "Vulkan renderer creation failed\n");
        return 1;
    }
    const ProteusGfxVertex3D vertices[] = {
        {-0.8f, -0.8f, 0.5f, 0.0f, 0.0f, {0, 255, 0, 255}},
        { 0.8f, -0.8f, 0.5f, 1.0f, 0.0f, {0, 255, 0, 255}},
        { 0.0f,  0.8f, 0.5f, 0.5f, 1.0f, {0, 255, 0, 255}},
    };
    const uint32_t indices[] = {0, 1, 2};
    const uint8_t clear[] = {10, 20, 30, 255};
    if (proteus_gfx_vulkan_render_colored(renderer, vertices, 3, indices, 3, clear) !=
        PROTEUS_GFX_VULKAN_OK) {
        std::fprintf(stderr, "Vulkan triangle submission failed\n");
        proteus_gfx_vulkan_destroy(renderer);
        return 1;
    }
    std::vector<uint8_t> pixels(32u * 32u * 4u);
    if (proteus_gfx_vulkan_read_pixels(renderer, pixels.data(), pixels.size()) !=
        PROTEUS_GFX_VULKAN_OK) {
        std::fprintf(stderr, "Vulkan image readback failed\n");
        proteus_gfx_vulkan_destroy(renderer);
        return 1;
    }
    const size_t center = (16u * 32u + 16u) * 4u;
    const size_t corner = (1u * 32u + 1u) * 4u;
    const bool center_green = pixels[center] < 2 && pixels[center + 1] > 250 &&
                              pixels[center + 2] < 2 && pixels[center + 3] > 250;
    const bool corner_clear = pixels[corner] == 10 && pixels[corner + 1] == 20 &&
                              pixels[corner + 2] == 30 && pixels[corner + 3] == 255;
    if (!center_green || !corner_clear) {
        std::fprintf(stderr, "Unexpected Vulkan pixels on device %s\n",
                     proteus_gfx_vulkan_device_name(renderer));
        proteus_gfx_vulkan_destroy(renderer);
        return 1;
    }
    std::printf("Vulkan offscreen pixel check passed on %s\n",
                proteus_gfx_vulkan_device_name(renderer));
    proteus_gfx_vulkan_destroy(renderer);
    return 0;
}
