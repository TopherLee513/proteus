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

const Camera3D* find_camera(const Node& node, bool ancestors_visible = true) {
    const bool visible = ancestors_visible && node.visible;
    if (!visible) return nullptr;
    if (const auto* camera = dynamic_cast<const Camera3D*>(&node)) return camera;
    for (const auto& child : node.children())
        if (const auto* camera = find_camera(*child, visible)) return camera;
    return nullptr;
}

bool inverse_affine(const Matrix4& matrix, Matrix4& inverse) {
    const float a00 = matrix[0], a01 = matrix[4], a02 = matrix[8];
    const float a10 = matrix[1], a11 = matrix[5], a12 = matrix[9];
    const float a20 = matrix[2], a21 = matrix[6], a22 = matrix[10];
    const float determinant = a00 * (a11 * a22 - a12 * a21) -
        a01 * (a10 * a22 - a12 * a20) + a02 * (a10 * a21 - a11 * a20);
    if (!std::isfinite(determinant) || std::abs(determinant) < 1e-8f) return false;
    const float reciprocal = 1.0f / determinant;
    const float b00 = (a11 * a22 - a12 * a21) * reciprocal;
    const float b01 = (a02 * a21 - a01 * a22) * reciprocal;
    const float b02 = (a01 * a12 - a02 * a11) * reciprocal;
    const float b10 = (a12 * a20 - a10 * a22) * reciprocal;
    const float b11 = (a00 * a22 - a02 * a20) * reciprocal;
    const float b12 = (a02 * a10 - a00 * a12) * reciprocal;
    const float b20 = (a10 * a21 - a11 * a20) * reciprocal;
    const float b21 = (a01 * a20 - a00 * a21) * reciprocal;
    const float b22 = (a00 * a11 - a01 * a10) * reciprocal;
    inverse = identity_matrix();
    inverse[0] = b00; inverse[4] = b01; inverse[8] = b02;
    inverse[1] = b10; inverse[5] = b11; inverse[9] = b12;
    inverse[2] = b20; inverse[6] = b21; inverse[10] = b22;
    const float x = matrix[12], y = matrix[13], z = matrix[14];
    inverse[12] = -(b00 * x + b01 * y + b02 * z);
    inverse[13] = -(b10 * x + b11 * y + b12 * z);
    inverse[14] = -(b20 * x + b21 * y + b22 * z);
    return true;
}

Vector3 normalized_or(Vector3 value, Vector3 fallback = {0, 0, 1}) {
    const float length_squared = value.x * value.x + value.y * value.y + value.z * value.z;
    if (!std::isfinite(length_squared) || length_squared <= 1e-16f) return fallback;
    const float reciprocal = 1.0f / std::sqrt(length_squared);
    return {value.x * reciprocal, value.y * reciprocal, value.z * reciprocal};
}

Vector3 subtract(Vector3 a, Vector3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }

bool make_camera_view_projection(const Camera3D& camera, float aspect, Matrix4& result,
                                 std::string& error) {
    if (camera.projection != Camera3DProjection::Perspective &&
        camera.projection != Camera3DProjection::Orthographic) {
        error = "Camera3D has an unknown projection mode";
        return false;
    }
    if (!std::isfinite(aspect) || aspect <= 0 || !std::isfinite(camera.near_plane) ||
        !std::isfinite(camera.far_plane) || camera.near_plane <= 0 ||
        camera.far_plane <= camera.near_plane) {
        error = "Camera3D has invalid viewport or clipping-plane values";
        return false;
    }
    Matrix4 view{};
    if (!inverse_affine(matrix_from_transform(camera.global_transform()), view)) {
        error = "Camera3D global transform is singular and cannot define a view";
        return false;
    }
    Matrix4 projection{};
    const float near_plane = camera.near_plane;
    const float far_plane = camera.far_plane;
    if (camera.projection == Camera3DProjection::Perspective) {
        if (!std::isfinite(camera.field_of_view_degrees) ||
            camera.field_of_view_degrees <= 0 || camera.field_of_view_degrees >= 180) {
            error = "Camera3D has an invalid field of view";
            return false;
        }
        constexpr float degrees_to_radians = 0.01745329251994329577f;
        const float focal = 1.0f / std::tan(
            camera.field_of_view_degrees * degrees_to_radians * 0.5f);
        projection[0] = focal / aspect;
        projection[5] = focal;
        projection[10] = (far_plane + near_plane) / (near_plane - far_plane);
        projection[11] = -1.0f;
        projection[14] = (2.0f * far_plane * near_plane) / (near_plane - far_plane);
    } else {
        if (!std::isfinite(camera.orthographic_size) || camera.orthographic_size <= 0) {
            error = "Camera3D has an invalid orthographic size";
            return false;
        }
        const float half_height = camera.orthographic_size * 0.5f;
        const float half_width = half_height * aspect;
        projection[0] = 1.0f / half_width;
        projection[5] = 1.0f / half_height;
        projection[10] = -2.0f / (far_plane - near_plane);
        projection[14] = -(far_plane + near_plane) / (far_plane - near_plane);
        projection[15] = 1.0f;
    }
    result = multiply(projection, view);
    error.clear();
    return true;
}

} // namespace

struct SceneGltfRenderer::Light {
    Vector3 direction_to_light;
    Color color;
    float energy = 1;
};

struct SceneGltfRenderer::Asset {
    struct Primitive {
        ProteusGfxMesh* mesh = nullptr;
        int32_t material = -1;
        std::vector<ProteusGfxVertex3D> vertices;
        std::vector<Vector3> normals;
        std::vector<uint32_t> indices;
        bool lighting_applied = false;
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
        if (material.base_color_image.empty() && material.base_color_image_data.empty()) continue;
        ProteusImage image{};
        const int image_result = material.base_color_image_data.empty()
            ? proteus_image_load(material.base_color_image.c_str(), &image)
            : proteus_image_load_memory(material.base_color_image_data.data(),
                material.base_color_image_data.size(), &image);
        if (image_result != 0) {
            error = material.base_color_image_data.empty()
                ? std::string("Could not load glTF base-color image '") +
                    material.base_color_image + "': " + proteus_image_error()
                : std::string("Could not decode embedded glTF base-color image") +
                    (material.base_color_image_mime_type.empty() ? "" :
                        " (" + material.base_color_image_mime_type + ")") +
                    ": " + proteus_image_error();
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
        if (!material.base_color_image.empty() || !material.base_color_image_data.empty()) {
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
            primitive.vertices = vertices;
            primitive.indices = surface.indices;
            primitive.normals = surface.normals;
            if (primitive.normals.size() != surface.positions.size()) {
                primitive.normals.assign(surface.positions.size(), Vector3{});
                for (std::size_t index = 0; index + 2 < surface.indices.size(); index += 3) {
                    const auto a = surface.indices[index];
                    const auto b = surface.indices[index + 1];
                    const auto c = surface.indices[index + 2];
                    const auto face_normal = cross(
                        subtract(surface.positions[b], surface.positions[a]),
                        subtract(surface.positions[c], surface.positions[a]));
                    for (const auto vertex_index : {a, b, c}) {
                        auto& normal = primitive.normals[vertex_index];
                        normal.x += face_normal.x;
                        normal.y += face_normal.y;
                        normal.z += face_normal.z;
                    }
                }
            }
            for (auto& normal : primitive.normals) normal = normalized_or(normal);
            const auto result = proteus_gfx_mesh_create_3d(device_,
                primitive.vertices.data(),
                static_cast<uint32_t>(vertices.size()), primitive.indices.data(),
                static_cast<uint32_t>(primitive.indices.size()), &primitive.mesh);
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
    lights_.clear();
    collect_lights(root, true, lights_);
    ProteusGfxCapabilitiesV1 capabilities{};
    capabilities.struct_size = sizeof(capabilities);
    if (proteus_gfx_get_capabilities_v1(device_, &capabilities) == PROTEUS_GFX_OK &&
        !(capabilities.supported & PROTEUS_GFX_CAP_DEPTH_TEST)) {
        struct DrawItem { const MeshInstance3D* instance; float depth; };
        std::vector<DrawItem> items;
        const auto collect = [&](const auto& self, const Node& node, bool parent_visible) -> void {
            const bool visible = parent_visible && node.visible;
            if (!visible) return;
            if (const auto* instance = dynamic_cast<const MeshInstance3D*>(&node);
                instance && !instance->mesh_path.empty()) {
                const auto world = matrix_from_transform(instance->global_transform());
                const float x = view_projection[0] * world[12] + view_projection[4] * world[13] +
                    view_projection[8] * world[14] + view_projection[12];
                const float y = view_projection[1] * world[12] + view_projection[5] * world[13] +
                    view_projection[9] * world[14] + view_projection[13];
                const float z = view_projection[2] * world[12] + view_projection[6] * world[13] +
                    view_projection[10] * world[14] + view_projection[14];
                const float w = view_projection[3] * world[12] + view_projection[7] * world[13] +
                    view_projection[11] * world[14] + view_projection[15];
                const float depth = std::isfinite(z) && std::isfinite(w) && std::abs(w) > 1e-8f
                    ? z / w : 0.0f;
                items.push_back({instance, depth});
            }
            for (const auto& child : node.children()) self(self, *child, visible);
        };
        collect(collect, root, true);
        std::stable_sort(items.begin(), items.end(), [](const DrawItem& a, const DrawItem& b) {
            return a.depth > b.depth;
        });
        for (const auto& item : items)
            if (!draw_instance(*item.instance, view_projection, lights_, error)) return false;
        return true;
    }
    return draw_node(root, view_projection, true, lights_, error);
}

bool SceneGltfRenderer::draw(const Node& root, std::string& error) {
    if (!device_) {
        error = "Scene glTF renderer requires a graphics device";
        return false;
    }
    const auto* camera = find_camera(root);
    if (!camera) {
        error = "Scene has no visible Camera3D for rendering";
        return false;
    }
    ProteusGfxCapabilitiesV1 capabilities{};
    capabilities.struct_size = sizeof(capabilities);
    if (proteus_gfx_get_capabilities_v1(device_, &capabilities) != PROTEUS_GFX_OK ||
        !capabilities.width || !capabilities.height) {
        error = "Graphics device did not report valid camera viewport dimensions";
        return false;
    }
    Matrix4 view_projection{};
    if (!make_camera_view_projection(*camera,
            static_cast<float>(capabilities.width) / static_cast<float>(capabilities.height),
            view_projection, error)) return false;
    return draw(root, view_projection.data(), error);
}

bool SceneGltfRenderer::draw_node(const Node& node, const float view_projection[16],
                                  bool ancestors_visible, const std::vector<Light>& lights,
                                  std::string& error) {
    const bool visible = ancestors_visible && node.visible;
    if (visible) {
        if (const auto* instance = dynamic_cast<const MeshInstance3D*>(&node);
            instance && !instance->mesh_path.empty()) {
            if (!draw_instance(*instance, view_projection, lights, error)) return false;
        }
    }
    for (const auto& child : node.children())
        if (!draw_node(*child, view_projection, visible, lights, error)) return false;
    return true;
}

bool SceneGltfRenderer::draw_instance(const MeshInstance3D& instance,
                                      const float view_projection[16],
                                      const std::vector<Light>& lights,
                                      std::string& error) {
    Asset* asset = asset_for(instance.mesh_path, error);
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
        const auto scene_world = matrix_from_transform(instance.global_transform());
        const auto model_world = multiply(scene_world, node_world.back());
        Matrix4 inverse_model{};
        const bool normal_matrix_valid = inverse_affine(model_world, inverse_model);
        Matrix4 view{};
        std::copy(view_projection, view_projection + 16, view.begin());
        const auto complete_mvp = multiply(view, model_world);
        for (auto& primitive : asset->gpu_meshes[static_cast<std::size_t>(imported.mesh)]) {
            void* texture = nullptr;
            if (primitive.material >= 0 &&
                static_cast<std::size_t>(primitive.material) < asset->textures.size())
                texture = asset->textures[static_cast<std::size_t>(primitive.material)];
            if (!lights.empty() || primitive.lighting_applied) {
                auto lit_vertices = primitive.vertices;
                constexpr float ambient = 0.12f;
                for (std::size_t vertex_index = 0;
                     !lights.empty() && vertex_index < lit_vertices.size(); ++vertex_index) {
                    Vector3 normal = primitive.normals[vertex_index];
                    if (normal_matrix_valid) {
                        normal = {
                            inverse_model[0] * normal.x + inverse_model[1] * normal.y + inverse_model[2] * normal.z,
                            inverse_model[4] * normal.x + inverse_model[5] * normal.y + inverse_model[6] * normal.z,
                            inverse_model[8] * normal.x + inverse_model[9] * normal.y + inverse_model[10] * normal.z};
                    }
                    normal = normalized_or(normal);
                    float illumination[3]{ambient, ambient, ambient};
                    for (const auto& light : lights) {
                        const float diffuse = std::max(0.0f, dot(normal, light.direction_to_light)) *
                            std::max(0.0f, light.energy);
                        illumination[0] += diffuse * std::max(0.0f, light.color.r);
                        illumination[1] += diffuse * std::max(0.0f, light.color.g);
                        illumination[2] += diffuse * std::max(0.0f, light.color.b);
                    }
                    for (int channel = 0; channel < 3; ++channel) {
                        const float base = static_cast<float>(primitive.vertices[vertex_index].rgba[channel]) /
                            255.0f;
                        lit_vertices[vertex_index].rgba[channel] = color_byte(
                            base * std::min(1.0f, illumination[channel]));
                    }
                }
                const auto update_result = proteus_gfx_mesh_update_3d(device_, primitive.mesh,
                    lit_vertices.data(), static_cast<uint32_t>(lit_vertices.size()),
                    primitive.indices.data(), static_cast<uint32_t>(primitive.indices.size()));
                if (update_result != PROTEUS_GFX_OK) {
                    error = "Graphics backend could not update lit glTF mesh vertices";
                    return false;
                }
                primitive.lighting_applied = !lights.empty();
            }
            const auto result = proteus_gfx_draw_mesh_3d(device_, primitive.mesh,
                texture, complete_mvp.data());
            if (result != PROTEUS_GFX_OK) {
                error = "Graphics backend failed to draw a scene glTF mesh";
                return false;
            }
        }
    }
    error.clear();
    return true;
}

void SceneGltfRenderer::collect_lights(const Node& node, bool ancestors_visible,
                                       std::vector<Light>& lights) const {
    const bool visible = ancestors_visible && node.visible;
    if (!visible) return;
    if (const auto* light = dynamic_cast<const DirectionalLight3D*>(&node)) {
        const auto transform = matrix_from_transform(light->global_transform());
        const Vector3 direction = normalized_or({transform[8], transform[9], transform[10]});
        if (std::isfinite(light->energy) && light->energy > 0 &&
            std::isfinite(light->color.r) && std::isfinite(light->color.g) &&
            std::isfinite(light->color.b))
            lights.push_back({direction, light->color, light->energy});
    }
    for (const auto& child : node.children()) collect_lights(*child, visible, lights);
}

} // namespace proteus
