#ifndef PROTEUS_GFX_VULKAN_H
#define PROTEUS_GFX_VULKAN_H

#include <proteus/gfx_geometry.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProteusGfxVulkan ProteusGfxVulkan;

typedef enum ProteusGfxVulkanResult {
    PROTEUS_GFX_VULKAN_OK = 0,
    PROTEUS_GFX_VULKAN_INVALID_ARGUMENT = 1,
    PROTEUS_GFX_VULKAN_UNSUPPORTED = 2,
    PROTEUS_GFX_VULKAN_OUT_OF_MEMORY = 3,
    PROTEUS_GFX_VULKAN_DEVICE_ERROR = 4
} ProteusGfxVulkanResult;

/** Create an offscreen Vulkan renderer with an RGBA8 color image.
 *
 * The renderer owns its Vulkan instance, graphics device/queue, command pool,
 * pipeline, color target, vertex/index buffers, and readback buffer. No window
 * system or presentation surface is created. At least one graphics queue and
 * host-visible coherent buffer memory are required.
 */
ProteusGfxVulkanResult proteus_gfx_vulkan_create(
    uint32_t width, uint32_t height, uint32_t vertex_capacity,
    uint32_t index_capacity, ProteusGfxVulkan **renderer_out);

/** Wait for renderer-owned GPU work and release all owned Vulkan resources. */
void proteus_gfx_vulkan_destroy(ProteusGfxVulkan *renderer);

/** Clear and draw indexed clip-space triangles. Z uses Vulkan's [0,1] range.
 * Vertex RGBA8 colors are interpolated. This call is synchronous and waits for
 * the submitted command buffer before returning.
 */
ProteusGfxVulkanResult proteus_gfx_vulkan_render_colored(
    ProteusGfxVulkan *renderer, const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count,
    const uint8_t clear_rgba[4]);

/** Copy the last completed frame to tightly packed top-to-bottom RGBA8 pixels.
 * `destination_bytes` must be at least width * height * 4.
 */
ProteusGfxVulkanResult proteus_gfx_vulkan_read_pixels(
    ProteusGfxVulkan *renderer, uint8_t *destination, uint64_t destination_bytes);

/** Return the offscreen target dimensions. */
ProteusGfxVulkanResult proteus_gfx_vulkan_get_size(
    const ProteusGfxVulkan *renderer, uint32_t *width_out, uint32_t *height_out);

/** Return the selected physical-device name, owned by the renderer. */
const char *proteus_gfx_vulkan_device_name(const ProteusGfxVulkan *renderer);

#ifdef __cplusplus
}
#endif

#endif
