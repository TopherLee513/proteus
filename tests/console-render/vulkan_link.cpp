#include <proteus/gfx_vulkan.h>

int main() {
    auto * volatile create = &proteus_gfx_vulkan_create;
    auto * volatile destroy = &proteus_gfx_vulkan_destroy;
    auto * volatile render = &proteus_gfx_vulkan_render_colored;
    auto * volatile read_pixels = &proteus_gfx_vulkan_read_pixels;
    auto * volatile get_size = &proteus_gfx_vulkan_get_size;
    auto * volatile device_name = &proteus_gfx_vulkan_device_name;
    return !create || !destroy || !render || !read_pixels || !get_size || !device_name;
}
