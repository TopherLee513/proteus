#include <proteus/gfx_vulkan.h>

#include <vulkan/vulkan.h>

#include "proteus_vulkan_shaders.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>

struct ProteusGfxVulkan {
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t vertex_capacity = 0;
    uint32_t index_capacity = 0;
    VkDeviceSize vertex_bytes = 0;
    VkDeviceSize index_bytes = 0;
    VkDeviceSize image_bytes = 0;
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physical_device = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    uint32_t queue_family = 0;
    VkCommandPool command_pool = VK_NULL_HANDLE;
    VkCommandBuffer command_buffer = VK_NULL_HANDLE;
    VkFence frame_fence = VK_NULL_HANDLE;
    bool device_error = false;
    VkImage color_image = VK_NULL_HANDLE;
    VkDeviceMemory color_memory = VK_NULL_HANDLE;
    VkImageView color_view = VK_NULL_HANDLE;
    VkRenderPass render_pass = VK_NULL_HANDLE;
    VkFramebuffer framebuffer = VK_NULL_HANDLE;
    VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;
    VkBuffer vertex_buffer = VK_NULL_HANDLE;
    VkDeviceMemory vertex_memory = VK_NULL_HANDLE;
    VkBuffer index_buffer = VK_NULL_HANDLE;
    VkDeviceMemory index_memory = VK_NULL_HANDLE;
    VkBuffer readback_buffer = VK_NULL_HANDLE;
    VkDeviceMemory readback_memory = VK_NULL_HANDLE;
    char physical_device_name[VK_MAX_PHYSICAL_DEVICE_NAME_SIZE]{};
    bool has_frame = false;
};

namespace {

uint32_t find_memory_type(ProteusGfxVulkan *renderer, uint32_t type_bits,
                          VkMemoryPropertyFlags required) {
    VkPhysicalDeviceMemoryProperties properties{};
    vkGetPhysicalDeviceMemoryProperties(renderer->physical_device, &properties);
    for (uint32_t i = 0; i < properties.memoryTypeCount; ++i) {
        if ((type_bits & (1u << i)) != 0 &&
            (properties.memoryTypes[i].propertyFlags & required) == required) return i;
    }
    return UINT32_MAX;
}

ProteusGfxVulkanResult result_from_vk(VkResult result) {
    if (result == VK_ERROR_OUT_OF_HOST_MEMORY || result == VK_ERROR_OUT_OF_DEVICE_MEMORY) {
        return PROTEUS_GFX_VULKAN_OUT_OF_MEMORY;
    }
    return result == VK_SUCCESS ? PROTEUS_GFX_VULKAN_OK : PROTEUS_GFX_VULKAN_DEVICE_ERROR;
}

bool create_buffer(ProteusGfxVulkan *renderer, VkDeviceSize bytes,
                   VkBufferUsageFlags usage, VkBuffer *buffer_out,
                   VkDeviceMemory *memory_out) {
    VkBufferCreateInfo buffer_info{};
    buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_info.size = bytes;
    buffer_info.usage = usage;
    buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(renderer->device, &buffer_info, nullptr, buffer_out) != VK_SUCCESS) return false;

    VkMemoryRequirements requirements{};
    vkGetBufferMemoryRequirements(renderer->device, *buffer_out, &requirements);
    const uint32_t memory_type = find_memory_type(renderer, requirements.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (memory_type == UINT32_MAX) return false;
    VkMemoryAllocateInfo allocation{};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = memory_type;
    if (vkAllocateMemory(renderer->device, &allocation, nullptr, memory_out) != VK_SUCCESS) return false;
    return vkBindBufferMemory(renderer->device, *buffer_out, *memory_out, 0) == VK_SUCCESS;
}

bool create_image(ProteusGfxVulkan *renderer) {
    VkImageCreateInfo image_info{};
    image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    image_info.imageType = VK_IMAGE_TYPE_2D;
    image_info.format = VK_FORMAT_R8G8B8A8_UNORM;
    image_info.extent = {renderer->width, renderer->height, 1};
    image_info.mipLevels = 1;
    image_info.arrayLayers = 1;
    image_info.samples = VK_SAMPLE_COUNT_1_BIT;
    image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    image_info.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vkCreateImage(renderer->device, &image_info, nullptr, &renderer->color_image) != VK_SUCCESS) {
        return false;
    }
    VkMemoryRequirements requirements{};
    vkGetImageMemoryRequirements(renderer->device, renderer->color_image, &requirements);
    uint32_t memory_type = find_memory_type(renderer, requirements.memoryTypeBits,
                                             VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (memory_type == UINT32_MAX) memory_type = find_memory_type(renderer, requirements.memoryTypeBits, 0);
    if (memory_type == UINT32_MAX) return false;
    VkMemoryAllocateInfo allocation{};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = memory_type;
    if (vkAllocateMemory(renderer->device, &allocation, nullptr, &renderer->color_memory) != VK_SUCCESS ||
        vkBindImageMemory(renderer->device, renderer->color_image, renderer->color_memory, 0) != VK_SUCCESS) {
        return false;
    }
    VkImageViewCreateInfo view_info{};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = renderer->color_image;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view_info.format = VK_FORMAT_R8G8B8A8_UNORM;
    view_info.components = {VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
                            VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY};
    view_info.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    return vkCreateImageView(renderer->device, &view_info, nullptr, &renderer->color_view) == VK_SUCCESS;
}

bool create_render_pass(ProteusGfxVulkan *renderer) {
    VkAttachmentDescription attachment{};
    attachment.format = VK_FORMAT_R8G8B8A8_UNORM;
    attachment.samples = VK_SAMPLE_COUNT_1_BIT;
    attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    attachment.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    VkAttachmentReference color_reference{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &color_reference;
    VkSubpassDependency dependencies[2]{};
    dependencies[0].srcSubpass = VK_SUBPASS_EXTERNAL;
    dependencies[0].dstSubpass = 0;
    dependencies[0].srcStageMask = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    dependencies[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependencies[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    dependencies[1].srcSubpass = 0;
    dependencies[1].dstSubpass = VK_SUBPASS_EXTERNAL;
    dependencies[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependencies[1].dstStageMask = VK_PIPELINE_STAGE_TRANSFER_BIT;
    dependencies[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    dependencies[1].dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    VkRenderPassCreateInfo pass_info{};
    pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    pass_info.attachmentCount = 1;
    pass_info.pAttachments = &attachment;
    pass_info.subpassCount = 1;
    pass_info.pSubpasses = &subpass;
    pass_info.dependencyCount = 2;
    pass_info.pDependencies = dependencies;
    return vkCreateRenderPass(renderer->device, &pass_info, nullptr, &renderer->render_pass) == VK_SUCCESS;
}

VkShaderModule create_shader_module(ProteusGfxVulkan *renderer,
                                    const uint8_t *code, size_t code_bytes) {
    VkShaderModuleCreateInfo shader_info{};
    shader_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    shader_info.codeSize = code_bytes;
    shader_info.pCode = reinterpret_cast<const uint32_t *>(code);
    VkShaderModule shader = VK_NULL_HANDLE;
    if (vkCreateShaderModule(renderer->device, &shader_info, nullptr, &shader) != VK_SUCCESS) {
        return VK_NULL_HANDLE;
    }
    return shader;
}

bool create_pipeline(ProteusGfxVulkan *renderer) {
    VkShaderModule vertex_shader = create_shader_module(renderer,
        proteus_vulkan_shaders::color_vert, proteus_vulkan_shaders::color_vert_size);
    VkShaderModule fragment_shader = create_shader_module(renderer,
        proteus_vulkan_shaders::color_frag, proteus_vulkan_shaders::color_frag_size);
    if (vertex_shader == VK_NULL_HANDLE || fragment_shader == VK_NULL_HANDLE) {
        if (vertex_shader) vkDestroyShaderModule(renderer->device, vertex_shader, nullptr);
        if (fragment_shader) vkDestroyShaderModule(renderer->device, fragment_shader, nullptr);
        return false;
    }

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vertex_shader;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fragment_shader;
    stages[1].pName = "main";

    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = sizeof(ProteusGfxVertex3D);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    VkVertexInputAttributeDescription attributes[2]{};
    attributes[0] = {0, 0, VK_FORMAT_R32G32B32_SFLOAT,
                     static_cast<uint32_t>(offsetof(ProteusGfxVertex3D, x))};
    attributes[1] = {1, 0, VK_FORMAT_R8G8B8A8_UNORM,
                     static_cast<uint32_t>(offsetof(ProteusGfxVertex3D, rgba))};
    VkPipelineVertexInputStateCreateInfo vertex_input{};
    vertex_input.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertex_input.vertexBindingDescriptionCount = 1;
    vertex_input.pVertexBindingDescriptions = &binding;
    vertex_input.vertexAttributeDescriptionCount = 2;
    vertex_input.pVertexAttributeDescriptions = attributes;
    VkPipelineInputAssemblyStateCreateInfo assembly{};
    assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkViewport viewport{0.0f, 0.0f, static_cast<float>(renderer->width),
                        static_cast<float>(renderer->height), 0.0f, 1.0f};
    VkRect2D scissor{{0, 0}, {renderer->width, renderer->height}};
    VkPipelineViewportStateCreateInfo viewport_state{};
    viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewport_state.viewportCount = 1;
    viewport_state.pViewports = &viewport;
    viewport_state.scissorCount = 1;
    viewport_state.pScissors = &scissor;
    VkPipelineRasterizationStateCreateInfo rasterization{};
    rasterization.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterization.polygonMode = VK_POLYGON_MODE_FILL;
    rasterization.cullMode = VK_CULL_MODE_NONE;
    rasterization.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterization.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo multisample{};
    multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState blend_attachment{};
    blend_attachment.blendEnable = VK_TRUE;
    blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blend_attachment.colorBlendOp = VK_BLEND_OP_ADD;
    blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blend_attachment.alphaBlendOp = VK_BLEND_OP_ADD;
    blend_attachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo blend{};
    blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    blend.attachmentCount = 1;
    blend.pAttachments = &blend_attachment;
    VkPipelineLayoutCreateInfo layout_info{};
    layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    if (vkCreatePipelineLayout(renderer->device, &layout_info, nullptr,
                               &renderer->pipeline_layout) != VK_SUCCESS) {
        vkDestroyShaderModule(renderer->device, vertex_shader, nullptr);
        vkDestroyShaderModule(renderer->device, fragment_shader, nullptr);
        return false;
    }
    VkGraphicsPipelineCreateInfo pipeline_info{};
    pipeline_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipeline_info.stageCount = 2;
    pipeline_info.pStages = stages;
    pipeline_info.pVertexInputState = &vertex_input;
    pipeline_info.pInputAssemblyState = &assembly;
    pipeline_info.pViewportState = &viewport_state;
    pipeline_info.pRasterizationState = &rasterization;
    pipeline_info.pMultisampleState = &multisample;
    pipeline_info.pColorBlendState = &blend;
    pipeline_info.layout = renderer->pipeline_layout;
    pipeline_info.renderPass = renderer->render_pass;
    pipeline_info.subpass = 0;
    const VkResult result = vkCreateGraphicsPipelines(renderer->device, VK_NULL_HANDLE,
        1, &pipeline_info, nullptr, &renderer->pipeline);
    vkDestroyShaderModule(renderer->device, vertex_shader, nullptr);
    vkDestroyShaderModule(renderer->device, fragment_shader, nullptr);
    return result == VK_SUCCESS;
}

bool initialize_renderer(ProteusGfxVulkan *renderer) {
    VkApplicationInfo application{};
    application.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    application.pApplicationName = "Proteus Engine Vulkan Reference";
    application.applicationVersion = VK_MAKE_VERSION(0, 0, 1);
    application.pEngineName = "Proteus Engine";
    application.engineVersion = VK_MAKE_VERSION(0, 0, 1);
    application.apiVersion = VK_API_VERSION_1_0;
    VkInstanceCreateInfo instance_info{};
    instance_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instance_info.pApplicationInfo = &application;
    if (vkCreateInstance(&instance_info, nullptr, &renderer->instance) != VK_SUCCESS) return false;

    uint32_t physical_count = 0;
    if (vkEnumeratePhysicalDevices(renderer->instance, &physical_count, nullptr) != VK_SUCCESS ||
        !physical_count) return false;
    VkPhysicalDevice *physical_devices = new (std::nothrow) VkPhysicalDevice[physical_count];
    if (!physical_devices) return false;
    if (vkEnumeratePhysicalDevices(renderer->instance, &physical_count, physical_devices) != VK_SUCCESS) {
        delete[] physical_devices;
        return false;
    }
    for (uint32_t device_index = 0; device_index < physical_count; ++device_index) {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(physical_devices[device_index], &properties);
        if (renderer->width > properties.limits.maxImageDimension2D ||
            renderer->height > properties.limits.maxImageDimension2D) continue;
        VkFormatProperties format_properties{};
        vkGetPhysicalDeviceFormatProperties(physical_devices[device_index],
            VK_FORMAT_R8G8B8A8_UNORM, &format_properties);
        const VkFormatFeatureFlags needed = VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT |
                                            VK_FORMAT_FEATURE_TRANSFER_SRC_BIT;
        if ((format_properties.optimalTilingFeatures & needed) != needed) continue;
        uint32_t family_count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(physical_devices[device_index],
                                                  &family_count, nullptr);
        VkQueueFamilyProperties *families = new (std::nothrow) VkQueueFamilyProperties[family_count];
        if (!families) continue;
        vkGetPhysicalDeviceQueueFamilyProperties(physical_devices[device_index],
                                                  &family_count, families);
        for (uint32_t family = 0; family < family_count; ++family) {
            if (families[family].queueCount &&
                (families[family].queueFlags & VK_QUEUE_GRAPHICS_BIT)) {
                renderer->physical_device = physical_devices[device_index];
                renderer->queue_family = family;
                std::strncpy(renderer->physical_device_name, properties.deviceName,
                             sizeof(renderer->physical_device_name) - 1);
                break;
            }
        }
        delete[] families;
        if (renderer->physical_device != VK_NULL_HANDLE) break;
    }
    delete[] physical_devices;
    if (renderer->physical_device == VK_NULL_HANDLE) return false;

    const float priority = 1.0f;
    VkDeviceQueueCreateInfo queue_info{};
    queue_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue_info.queueFamilyIndex = renderer->queue_family;
    queue_info.queueCount = 1;
    queue_info.pQueuePriorities = &priority;
    VkDeviceCreateInfo device_info{};
    device_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    device_info.queueCreateInfoCount = 1;
    device_info.pQueueCreateInfos = &queue_info;
    if (vkCreateDevice(renderer->physical_device, &device_info, nullptr, &renderer->device) != VK_SUCCESS) {
        return false;
    }
    vkGetDeviceQueue(renderer->device, renderer->queue_family, 0, &renderer->queue);

    VkCommandPoolCreateInfo pool_info{};
    pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pool_info.queueFamilyIndex = renderer->queue_family;
    if (vkCreateCommandPool(renderer->device, &pool_info, nullptr,
                            &renderer->command_pool) != VK_SUCCESS) return false;
    VkCommandBufferAllocateInfo command_info{};
    command_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    command_info.commandPool = renderer->command_pool;
    command_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    command_info.commandBufferCount = 1;
    if (vkAllocateCommandBuffers(renderer->device, &command_info,
                                 &renderer->command_buffer) != VK_SUCCESS) return false;
    VkFenceCreateInfo fence_info{};
    fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fence_info.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    if (vkCreateFence(renderer->device, &fence_info, nullptr, &renderer->frame_fence) != VK_SUCCESS) {
        return false;
    }

    if (!create_image(renderer) || !create_render_pass(renderer)) return false;
    VkFramebufferCreateInfo framebuffer_info{};
    framebuffer_info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    framebuffer_info.renderPass = renderer->render_pass;
    framebuffer_info.attachmentCount = 1;
    framebuffer_info.pAttachments = &renderer->color_view;
    framebuffer_info.width = renderer->width;
    framebuffer_info.height = renderer->height;
    framebuffer_info.layers = 1;
    if (vkCreateFramebuffer(renderer->device, &framebuffer_info, nullptr,
                            &renderer->framebuffer) != VK_SUCCESS || !create_pipeline(renderer)) {
        return false;
    }

    renderer->vertex_bytes = static_cast<VkDeviceSize>(renderer->vertex_capacity) *
                             sizeof(ProteusGfxVertex3D);
    renderer->index_bytes = static_cast<VkDeviceSize>(renderer->index_capacity) * sizeof(uint32_t);
    renderer->image_bytes = static_cast<VkDeviceSize>(renderer->width) * renderer->height * 4u;
    return create_buffer(renderer, renderer->vertex_bytes, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                         &renderer->vertex_buffer, &renderer->vertex_memory) &&
           create_buffer(renderer, renderer->index_bytes, VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                         &renderer->index_buffer, &renderer->index_memory) &&
           create_buffer(renderer, renderer->image_bytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                         &renderer->readback_buffer, &renderer->readback_memory);
}

void destroy_renderer(ProteusGfxVulkan *renderer) {
    if (!renderer) return;
    if (renderer->device != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(renderer->device);
        if (renderer->pipeline) vkDestroyPipeline(renderer->device, renderer->pipeline, nullptr);
        if (renderer->pipeline_layout) vkDestroyPipelineLayout(renderer->device, renderer->pipeline_layout, nullptr);
        if (renderer->framebuffer) vkDestroyFramebuffer(renderer->device, renderer->framebuffer, nullptr);
        if (renderer->render_pass) vkDestroyRenderPass(renderer->device, renderer->render_pass, nullptr);
        if (renderer->color_view) vkDestroyImageView(renderer->device, renderer->color_view, nullptr);
        if (renderer->color_image) vkDestroyImage(renderer->device, renderer->color_image, nullptr);
        if (renderer->color_memory) vkFreeMemory(renderer->device, renderer->color_memory, nullptr);
        if (renderer->vertex_buffer) vkDestroyBuffer(renderer->device, renderer->vertex_buffer, nullptr);
        if (renderer->vertex_memory) vkFreeMemory(renderer->device, renderer->vertex_memory, nullptr);
        if (renderer->index_buffer) vkDestroyBuffer(renderer->device, renderer->index_buffer, nullptr);
        if (renderer->index_memory) vkFreeMemory(renderer->device, renderer->index_memory, nullptr);
        if (renderer->readback_buffer) vkDestroyBuffer(renderer->device, renderer->readback_buffer, nullptr);
        if (renderer->readback_memory) vkFreeMemory(renderer->device, renderer->readback_memory, nullptr);
        if (renderer->frame_fence) vkDestroyFence(renderer->device, renderer->frame_fence, nullptr);
        if (renderer->command_pool) vkDestroyCommandPool(renderer->device, renderer->command_pool, nullptr);
        vkDestroyDevice(renderer->device, nullptr);
    }
    if (renderer->instance) vkDestroyInstance(renderer->instance, nullptr);
    delete renderer;
}

} // namespace

extern "C" ProteusGfxVulkanResult proteus_gfx_vulkan_create(
    uint32_t width, uint32_t height, uint32_t vertex_capacity, uint32_t index_capacity,
    ProteusGfxVulkan **renderer_out) {
    if (renderer_out) *renderer_out = nullptr;
    const uint64_t max_image_pixels = std::numeric_limits<size_t>::max() / 4u;
    if (!renderer_out || !width || !height || !vertex_capacity || !index_capacity ||
        index_capacity % 3u || width > max_image_pixels / height ||
        vertex_capacity > std::numeric_limits<VkDeviceSize>::max() / sizeof(ProteusGfxVertex3D) ||
        index_capacity > std::numeric_limits<VkDeviceSize>::max() / sizeof(uint32_t)) {
        return PROTEUS_GFX_VULKAN_INVALID_ARGUMENT;
    }
    auto *renderer = new (std::nothrow) ProteusGfxVulkan;
    if (!renderer) return PROTEUS_GFX_VULKAN_OUT_OF_MEMORY;
    renderer->width = width;
    renderer->height = height;
    renderer->vertex_capacity = vertex_capacity;
    renderer->index_capacity = index_capacity;
    if (!initialize_renderer(renderer)) {
        const ProteusGfxVulkanResult result = renderer->instance == VK_NULL_HANDLE
            ? PROTEUS_GFX_VULKAN_UNSUPPORTED : PROTEUS_GFX_VULKAN_DEVICE_ERROR;
        destroy_renderer(renderer);
        return result;
    }
    *renderer_out = renderer;
    return PROTEUS_GFX_VULKAN_OK;
}

extern "C" void proteus_gfx_vulkan_destroy(ProteusGfxVulkan *renderer) {
    destroy_renderer(renderer);
}

extern "C" ProteusGfxVulkanResult proteus_gfx_vulkan_render_colored(
    ProteusGfxVulkan *renderer, const ProteusGfxVertex3D *vertices,
    uint32_t vertex_count, const uint32_t *indices, uint32_t index_count,
    const uint8_t clear_rgba[4]) {
    if (!renderer || !clear_rgba || vertex_count > renderer->vertex_capacity ||
        index_count > renderer->index_capacity || index_count % 3u ||
        (vertex_count && !vertices) || (index_count && !indices)) {
        return PROTEUS_GFX_VULKAN_INVALID_ARGUMENT;
    }
    if (renderer->device_error) return PROTEUS_GFX_VULKAN_DEVICE_ERROR;
    for (uint32_t i = 0; i < vertex_count; ++i) {
        if (!std::isfinite(vertices[i].x) || !std::isfinite(vertices[i].y) ||
            !std::isfinite(vertices[i].z)) return PROTEUS_GFX_VULKAN_INVALID_ARGUMENT;
    }
    for (uint32_t i = 0; i < index_count; ++i) {
        if (indices[i] >= vertex_count) return PROTEUS_GFX_VULKAN_INVALID_ARGUMENT;
    }
    if (vertex_count) {
        void *mapped = nullptr;
        if (vkMapMemory(renderer->device, renderer->vertex_memory, 0,
                        renderer->vertex_bytes, 0, &mapped) != VK_SUCCESS) {
            return PROTEUS_GFX_VULKAN_DEVICE_ERROR;
        }
        std::memcpy(mapped, vertices, static_cast<size_t>(vertex_count) * sizeof(*vertices));
        vkUnmapMemory(renderer->device, renderer->vertex_memory);
    }
    if (index_count) {
        void *mapped = nullptr;
        if (vkMapMemory(renderer->device, renderer->index_memory, 0,
                        renderer->index_bytes, 0, &mapped) != VK_SUCCESS) {
            return PROTEUS_GFX_VULKAN_DEVICE_ERROR;
        }
        std::memcpy(mapped, indices, static_cast<size_t>(index_count) * sizeof(*indices));
        vkUnmapMemory(renderer->device, renderer->index_memory);
    }

    if (vkWaitForFences(renderer->device, 1, &renderer->frame_fence, VK_TRUE, UINT64_MAX) != VK_SUCCESS ||
        vkResetFences(renderer->device, 1, &renderer->frame_fence) != VK_SUCCESS ||
        vkResetCommandBuffer(renderer->command_buffer, 0) != VK_SUCCESS) {
        renderer->device_error = true;
        return PROTEUS_GFX_VULKAN_DEVICE_ERROR;
    }
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (vkBeginCommandBuffer(renderer->command_buffer, &begin) != VK_SUCCESS) {
        renderer->device_error = true;
        return PROTEUS_GFX_VULKAN_DEVICE_ERROR;
    }
    VkClearValue clear{};
    for (uint32_t component = 0; component < 4; ++component) {
        clear.color.float32[component] = clear_rgba[component] / 255.0f;
    }
    VkRenderPassBeginInfo pass_begin{};
    pass_begin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    pass_begin.renderPass = renderer->render_pass;
    pass_begin.framebuffer = renderer->framebuffer;
    pass_begin.renderArea = {{0, 0}, {renderer->width, renderer->height}};
    pass_begin.clearValueCount = 1;
    pass_begin.pClearValues = &clear;
    vkCmdBeginRenderPass(renderer->command_buffer, &pass_begin, VK_SUBPASS_CONTENTS_INLINE);
    if (index_count) {
        const VkDeviceSize offset = 0;
        vkCmdBindPipeline(renderer->command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, renderer->pipeline);
        vkCmdBindVertexBuffers(renderer->command_buffer, 0, 1, &renderer->vertex_buffer, &offset);
        vkCmdBindIndexBuffer(renderer->command_buffer, renderer->index_buffer, 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(renderer->command_buffer, index_count, 1, 0, 0, 0);
    }
    vkCmdEndRenderPass(renderer->command_buffer);
    VkBufferImageCopy copy{};
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    copy.imageExtent = {renderer->width, renderer->height, 1};
    vkCmdCopyImageToBuffer(renderer->command_buffer, renderer->color_image,
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, renderer->readback_buffer, 1, &copy);
    if (vkEndCommandBuffer(renderer->command_buffer) != VK_SUCCESS) {
        renderer->device_error = true;
        return PROTEUS_GFX_VULKAN_DEVICE_ERROR;
    }
    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &renderer->command_buffer;
    if (vkQueueSubmit(renderer->queue, 1, &submit, renderer->frame_fence) != VK_SUCCESS ||
        vkWaitForFences(renderer->device, 1, &renderer->frame_fence, VK_TRUE, UINT64_MAX) != VK_SUCCESS) {
        renderer->device_error = true;
        return PROTEUS_GFX_VULKAN_DEVICE_ERROR;
    }
    renderer->has_frame = true;
    return PROTEUS_GFX_VULKAN_OK;
}

extern "C" ProteusGfxVulkanResult proteus_gfx_vulkan_read_pixels(
    ProteusGfxVulkan *renderer, uint8_t *destination, uint64_t destination_bytes) {
    if (renderer && renderer->device_error) return PROTEUS_GFX_VULKAN_DEVICE_ERROR;
    if (!renderer || !destination || !renderer->has_frame ||
        destination_bytes < renderer->image_bytes) return PROTEUS_GFX_VULKAN_INVALID_ARGUMENT;
    void *mapped = nullptr;
    if (vkMapMemory(renderer->device, renderer->readback_memory, 0,
                    renderer->image_bytes, 0, &mapped) != VK_SUCCESS) {
        return PROTEUS_GFX_VULKAN_DEVICE_ERROR;
    }
    std::memcpy(destination, mapped, static_cast<size_t>(renderer->image_bytes));
    vkUnmapMemory(renderer->device, renderer->readback_memory);
    return PROTEUS_GFX_VULKAN_OK;
}

extern "C" ProteusGfxVulkanResult proteus_gfx_vulkan_get_size(
    const ProteusGfxVulkan *renderer, uint32_t *width_out, uint32_t *height_out) {
    if (width_out) *width_out = 0;
    if (height_out) *height_out = 0;
    if (!renderer || !width_out || !height_out) return PROTEUS_GFX_VULKAN_INVALID_ARGUMENT;
    *width_out = renderer->width;
    *height_out = renderer->height;
    return PROTEUS_GFX_VULKAN_OK;
}

extern "C" const char *proteus_gfx_vulkan_device_name(const ProteusGfxVulkan *renderer) {
    return renderer ? renderer->physical_device_name : nullptr;
}
