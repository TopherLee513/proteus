#include <proteus/scene_gltf_renderer.hpp>

#include <proteus/gltf_import.hpp>
#if PROTEUS_SCENE_GLTF_HAS_IMAGE
#include <proteus/image.h>
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace proteus {
namespace {

using Matrix4 = std::array<float, 16>;

Matrix4 identity_matrix() {
    return {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
}

Matrix4 multiply(const Matrix4& left, const Matrix4& right) {
    Matrix4 result{};
    for (std::size_t column = 0; column < 4; ++column)
        for (std::size_t row = 0; row < 4; ++row)
            for (std::size_t k = 0; k < 4; ++k)
                result[column * 4 + row] += left[k * 4 + row] * right[column * 4 + k];
    return result;
}

Matrix4 matrix_from_transform(const Transform3D& transform) {
    Matrix4 result = identity_matrix();
    for (std::size_t axis = 0; axis < 3; ++axis) {
        const auto& basis = transform.basis.rows[axis];
        result[axis * 4] = basis.x;
        result[axis * 4 + 1] = basis.y;
        result[axis * 4 + 2] = basis.z;
    }
    result[12] = transform.origin.x;
    result[13] = transform.origin.y;
    result[14] = transform.origin.z;
    return result;
}

uint8_t color_byte(float value) {
    if (!std::isfinite(value)) return 255;
    const float scaled = std::max(0.0f, std::min(1.0f, value)) * 255.0f;
    return static_cast<uint8_t>(scaled + 0.5f);
}

} // namespace

struct SceneGltfRenderer::Asset {
    struct Primitive {
        ProteusGfxMesh* mesh = nullptr;
        int32_t material = -1;
    };
    std::string path;
    ProteusGfxDevice* owner = nullptr;
    gltf::Model model;
    std::vector<std::vector<Primitive>> gpu_meshes;
    std::vector<void*> textures;

    ~Asset() {
        if (!owner) return;
        for (auto& mesh_primitives : gpu_meshes)
            for (auto& primitive : mesh_primitives)
                if (primitive.mesh) proteus_gfx_mesh_destroy(owner, primitive.mesh);
        for (void* texture : textures)
            if (texture) proteus_gfx_texture_destroy(owner, texture);
    }
};

SceneGltfRenderer::SceneGltfRenderer(ProteusGfxDevice* device) : device_(device) {}
SceneGltfRenderer::~SceneGltfRenderer() { clear(); }

void SceneGltfRenderer::clear() {
    assets_.clear();
}

SceneGltfRenderer::Asset* SceneGltfRenderer::asset_for(const std::string& path,
                                                       std::string& error) {
    if (const auto found = assets_.find(path); found != assets_.end()) return found->second.get();
    auto asset = std::make_unique<Asset>();
    asset->path = path;
    asset->owner = device_;
    if (!gltf::load(path, asset->model, error)) return nullptr;
    asset->gpu_meshes.resize(asset->model.meshes.size());
    asset->textures.resize(asset->model.materials.size(), nullptr);

#if PROTEUS_SCENE_GLTF_HAS_IMAGE
    for (std::size_t i = 0; i < asset->model.materials.size(); ++i) {
        const auto& material = asset->model.materials[i];
        if (material.base_color_image.empty()) continue;
        ProteusImage image{};
        if (proteus_image_load(material.base_color_image.c_str(), &image) != 0) {
            error = std::string("Could not load glTF base-color image '") +
                material.base_color_image + "': " + proteus_image_error();
            return nullptr;
        }
        const auto result = proteus_gfx_texture_create_rgba8(device_, image.rgba,
            static_cast<uint32_t>(image.width), static_cast<uint32_t>(image.height),
            static_cast<uint32_t>(image.width * 4), &asset->textures[i]);
        proteus_image_free(&image);
        if (result != PROTEUS_GFX_OK) {
            error = "Graphics backend could not create a glTF base-color texture";
            return nullptr;
        }
    }
#else
    for (const auto& material : asset->model.materials) {
        if (!material.base_color_image.empty()) {
            error = "This Engine build has no SDL2_image texture loader for glTF materials";
            return nullptr;
        }
    }
#endif

    for (std::size_t mesh_index = 0; mesh_index < asset->model.meshes.size(); ++mesh_index) {
        const auto& source_mesh = asset->model.meshes[mesh_index];
        auto& target_primitives = asset->gpu_meshes[mesh_index];
        target_primitives.reserve(source_mesh.primitives.size());
        for (const auto& source_primitive : source_mesh.primitives) {
            const auto& surface = source_primitive.surface;
            if (surface.positions.empty() || surface.indices.empty() ||
                surface.positions.size() > UINT32_MAX || surface.indices.size() > UINT32_MAX) {
                error = "glTF primitive has empty or oversized triangle data";
                return nullptr;
            }
            std::vector<ProteusGfxVertex3D> vertices(surface.positions.size());
            for (std::size_t vertex_index = 0; vertex_index < surface.positions.size(); ++vertex_index) {
                const auto& position = surface.positions[vertex_index];
                auto& vertex = vertices[vertex_index];
                vertex.x = position.x;
                vertex.y = position.y;
                vertex.z = position.z;
                if (vertex_index < surface.uvs.size()) {
                    vertex.u = surface.uvs[vertex_index].x;
                    vertex.v = 1.0f - surface.uvs[vertex_index].y;
                }
                const auto vertex_color = vertex_index < surface.colors.size()
                    ? surface.colors[vertex_index] : Color{};
                const auto base_color = surface.material >= 0 &&
                    static_cast<std::size_t>(surface.material) < asset->model.materials.size()
                    ? asset->model.materials[static_cast<std::size_t>(surface.material)].base_color
                    : Color{};
                vertex.rgba[0] = color_byte(vertex_color.r * base_color.r);
                vertex.rgba[1] = color_byte(vertex_color.g * base_color.g);
                vertex.rgba[2] = color_byte(vertex_color.b * base_color.b);
                vertex.rgba[3] = color_byte(vertex_color.a * base_color.a);
            }
            auto primitive = Asset::Primitive{};
            primitive.material = surface.material;
            const auto result = proteus_gfx_mesh_create_3d(device_, vertices.data(),
                static_cast<uint32_t>(vertices.size()), surface.indices.data(),
                static_cast<uint32_t>(surface.indices.size()), &primitive.mesh);
            if (result != PROTEUS_GFX_OK) {
                error = "Graphics backend could not create a glTF mesh";
                return nullptr;
            }
            target_primitives.push_back(primitive);
        }
    }
    error.clear();
    Asset* result = asset.get();
    assets_.emplace(path, std::move(asset));
    return result;
}

bool SceneGltfRenderer::draw(const Node& root, const float view_projection[16],
                             std::string& error) {
    error.clear();
    if (!device_ || !view_projection) {
        error = "Scene glTF renderer requires a graphics device and view-projection matrix";
        return false;
    }
    for (std::size_t i = 0; i < 16; ++i) {
        if (!std::isfinite(view_projection[i])) {
            error = "Scene view-projection matrix contains a non-finite value";
            return false;
        }
    }
    return draw_node(root, view_projection, true, error);
}

bool SceneGltfRenderer::draw_node(const Node& node, const float view_projection[16],
                                  bool ancestors_visible, std::string& error) {
    const bool visible = ancestors_visible && node.visible;
    if (visible) {
        if (const auto* instance = dynamic_cast<const MeshInstance3D*>(&node);
            instance && !instance->mesh_path.empty()) {
            Asset* asset = asset_for(instance->mesh_path, error);
            if (!asset) return false;
            std::vector<Matrix4> node_world;
            node_world.reserve(asset->model.nodes.size());
            for (std::size_t i = 0; i < asset->model.nodes.size(); ++i) {
                const auto& imported = asset->model.nodes[i];
                Matrix4 local{};
                std::copy(imported.local_matrix.begin(), imported.local_matrix.end(), local.begin());
                if (imported.parent >= 0) {
                    const auto parent = static_cast<std::size_t>(imported.parent);
                    if (parent >= node_world.size()) {
                        error = "glTF node hierarchy is not parent-before-child";
                        return false;
                    }
                    node_world.push_back(multiply(node_world[parent], local));
                } else node_world.push_back(local);
                if (imported.mesh < 0) continue;
                if (static_cast<std::size_t>(imported.mesh) >= asset->gpu_meshes.size()) {
                    error = "glTF node references a missing mesh";
                    return false;
                }
                const auto scene_world = matrix_from_transform(instance->global_transform());
                const auto model_world = multiply(scene_world, node_world.back());
                Matrix4 view{};
                std::copy(view_projection, view_projection + 16, view.begin());
                const auto complete_mvp = multiply(view, model_world);
                for (const auto& primitive : asset->gpu_meshes[static_cast<std::size_t>(imported.mesh)]) {
                    void* texture = nullptr;
                    if (primitive.material >= 0 &&
                        static_cast<std::size_t>(primitive.material) < asset->textures.size())
                        texture = asset->textures[static_cast<std::size_t>(primitive.material)];
                    const auto result = proteus_gfx_draw_mesh_3d(device_, primitive.mesh,
                        texture, complete_mvp.data());
                    if (result != PROTEUS_GFX_OK) {
                        error = "Graphics backend failed to draw a scene glTF mesh";
                        return false;
                    }
                }
            }
        }
    }
    for (const auto& child : node.children())
        if (!draw_node(*child, view_projection, visible, error)) return false;
    return true;
}

} // namespace proteus
