#define CGLTF_IMPLEMENTATION
#include <cgltf.h>

#include <proteus/gltf_import.hpp>

#if defined(PROTEUS_GLTF_SDL2_IO)
#include <SDL.h>
#endif

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <unordered_set>

namespace proteus::gltf {
namespace {

struct DataDeleter {
    void operator()(cgltf_data* data) const { if (data) cgltf_free(data); }
};
using DataPtr = std::unique_ptr<cgltf_data, DataDeleter>;

constexpr std::size_t max_embedded_image_bytes = 32u * 1024u * 1024u;

int base64_value(unsigned char value) {
    if (value >= 'A' && value <= 'Z') return value - 'A';
    if (value >= 'a' && value <= 'z') return value - 'a' + 26;
    if (value >= '0' && value <= '9') return value - '0' + 52;
    if (value == '+') return 62;
    if (value == '/') return 63;
    return -1;
}

bool decode_data_image(const char* uri, std::string& mime_type,
                       std::vector<uint8_t>& bytes, std::string& error) {
    const std::string value = uri ? uri : "";
    const auto comma = value.find(',');
    if (value.rfind("data:", 0) != 0 || comma == std::string::npos) {
        error = "embedded image data URI is malformed";
        return false;
    }
    const auto metadata = value.substr(5, comma - 5);
    const auto separator = metadata.find(';');
    if (separator == std::string::npos || metadata.substr(separator) != ";base64" ||
        separator == 0) {
        error = "embedded image must use a MIME type and base64 encoding";
        return false;
    }
    mime_type = metadata.substr(0, separator);
    const auto encoded = value.size() - comma - 1;
    if (encoded == 0 || encoded % 4 != 0 || encoded > (max_embedded_image_bytes * 4 / 3 + 4)) {
        error = "embedded image base64 length is invalid or exceeds 32 MiB";
        return false;
    }
    bytes.clear();
    bytes.reserve(encoded / 4 * 3);
    for (std::size_t i = comma + 1; i < value.size(); i += 4) {
        const int a = base64_value(static_cast<unsigned char>(value[i]));
        const int b = base64_value(static_cast<unsigned char>(value[i + 1]));
        const bool pad_c = value[i + 2] == '=';
        const bool pad_d = value[i + 3] == '=';
        const int c = pad_c ? 0 : base64_value(static_cast<unsigned char>(value[i + 2]));
        const int d = pad_d ? 0 : base64_value(static_cast<unsigned char>(value[i + 3]));
        const bool final = i + 4 == value.size();
        if (a < 0 || b < 0 || c < 0 || d < 0 || (pad_c && !pad_d) ||
            ((pad_c || pad_d) && !final)) {
            error = "embedded image contains invalid base64 data";
            return false;
        }
        const uint32_t packed = (static_cast<uint32_t>(a) << 18) |
            (static_cast<uint32_t>(b) << 12) | (static_cast<uint32_t>(c) << 6) |
            static_cast<uint32_t>(d);
        bytes.push_back(static_cast<uint8_t>((packed >> 16) & 0xff));
        if (!pad_c) bytes.push_back(static_cast<uint8_t>((packed >> 8) & 0xff));
        if (!pad_d) bytes.push_back(static_cast<uint8_t>(packed & 0xff));
        if (bytes.size() > max_embedded_image_bytes) {
            error = "embedded image exceeds 32 MiB";
            return false;
        }
    }
    return !bytes.empty();
}

bool copy_buffer_view_image(const cgltf_image* image, std::string& mime_type,
                            std::vector<uint8_t>& bytes, std::string& error) {
    if (!image || !image->buffer_view || !image->buffer_view->buffer ||
        !image->buffer_view->buffer->data) {
        error = "embedded image buffer view has no loaded buffer";
        return false;
    }
    const auto* view = image->buffer_view;
    const auto* buffer = view->buffer;
    if (view->offset > buffer->size || view->size > buffer->size - view->offset ||
        view->size == 0 || view->size > max_embedded_image_bytes) {
        error = "embedded image buffer view is outside its buffer or exceeds 32 MiB";
        return false;
    }
    const auto* source = static_cast<const uint8_t*>(buffer->data) + view->offset;
    bytes.assign(source, source + view->size);
    mime_type = image->mime_type ? image->mime_type : "";
    if (mime_type.empty()) {
        error = "embedded image buffer view is missing its MIME type";
        return false;
    }
    return true;
}

#if defined(PROTEUS_GLTF_SDL2_IO)
cgltf_result read_file(const cgltf_memory_options*, const cgltf_file_options*, const char* path,
                      cgltf_size* size, void** output) {
    if (!path || !size || !output) return cgltf_result_invalid_options;
    *size = 0;
    *output = nullptr;
    SDL_RWops* stream = SDL_RWFromFile(path, "rb");
    if (!stream) return cgltf_result_file_not_found;
    const Sint64 length = SDL_RWsize(stream);
    if (length < 0 || static_cast<uint64_t>(length) > static_cast<uint64_t>(SIZE_MAX)) {
        SDL_RWclose(stream);
        return cgltf_result_io_error;
    }
    void* bytes = SDL_malloc(static_cast<size_t>(length));
    if (length > 0 && (!bytes || SDL_RWread(stream, bytes, 1, static_cast<size_t>(length)) != static_cast<size_t>(length))) {
        SDL_free(bytes);
        SDL_RWclose(stream);
        return bytes ? cgltf_result_io_error : cgltf_result_out_of_memory;
    }
    SDL_RWclose(stream);
    *size = static_cast<cgltf_size>(length);
    *output = bytes;
    return cgltf_result_success;
}

void release_file(const cgltf_memory_options*, const cgltf_file_options*, void* bytes) {
    SDL_free(bytes);
}
#endif

std::string display_name(const char* name, const char* fallback) {
    return name && *name ? name : fallback;
}

std::string path_directory(const std::string& path) {
    const auto slash = path.find_last_of("/\\");
    if (slash == std::string::npos) return ".";
    if (slash == 0) return path.substr(0, 1);
    return path.substr(0, slash);
}

bool safe_external_uri(const std::string& asset_root, const char* raw_uri,
                       std::string* resolved, std::string& error) {
    if (!raw_uri || !*raw_uri) { error = "external resource has an empty URI"; return false; }
    std::string uri(raw_uri);
    if (uri.rfind("data:", 0) == 0) { error = "data URI is embedded, not an external path"; return false; }
    cgltf_decode_uri(uri.data());
    if (uri.empty() || uri.find(':') != std::string::npos || uri.find('\\') != std::string::npos) {
        error = "external URI must be a relative local path: " + uri;
        return false;
    }
    if (uri[0] == '/' || uri[0] == '\\') {
        error = "external URI must not be absolute: " + uri;
        return false;
    }
    std::size_t start = 0;
    while (start <= uri.size()) {
        const auto end = uri.find('/', start);
        const auto component = uri.substr(start, end == std::string::npos ? std::string::npos : end - start);
        if (component == "..") { error = "external URI cannot escape the glTF asset directory: " + uri; return false; }
        if (end == std::string::npos) break;
        start = end + 1;
    }
    if (resolved) *resolved = asset_root == "." ? uri : asset_root + (asset_root.back() == '/' ? "" : "/") + uri;
    return true;
}

const cgltf_accessor* attribute(const cgltf_primitive* primitive, cgltf_attribute_type type) {
    return cgltf_find_accessor(primitive, type, 0);
}

bool unpack_attribute(const cgltf_accessor* accessor, cgltf_size components,
                      cgltf_size vertex_count, std::vector<float>& values,
                      const char* label, std::string& error) {
    if (!accessor) return true;
    if (accessor->count != vertex_count || cgltf_num_components(accessor->type) != components) {
        error = std::string("glTF ") + label + " accessor has an unsupported shape or vertex count";
        return false;
    }
    if (vertex_count > static_cast<cgltf_size>(SIZE_MAX / components)) {
        error = std::string("glTF ") + label + " accessor is too large";
        return false;
    }
    values.resize(static_cast<std::size_t>(vertex_count * components));
    const auto unpacked = cgltf_accessor_unpack_floats(accessor, values.data(), values.size());
    if (unpacked != values.size()) {
        error = std::string("could not unpack glTF ") + label + " accessor";
        return false;
    }
    for (const float value : values) {
        if (!std::isfinite(value)) { error = std::string("glTF ") + label + " contains non-finite values"; return false; }
    }
    return true;
}

bool import_primitive(const cgltf_primitive* source, const cgltf_data* data,
                      Primitive& output, std::string& error) {
    if (source->type != cgltf_primitive_type_triangles &&
        source->type != cgltf_primitive_type_triangle_strip &&
        source->type != cgltf_primitive_type_triangle_fan) {
        error = "non-triangle glTF primitive mode is not supported";
        return false;
    }
    const auto* positions = attribute(source, cgltf_attribute_type_position);
    if (!positions || positions->type != cgltf_type_vec3 || positions->count == 0) {
        error = "glTF triangle primitive requires a non-empty VEC3 POSITION accessor";
        return false;
    }
    auto& surface = output.surface;
    surface.primitive = MeshPrimitive::Triangles;
    const cgltf_size vertex_count = positions->count;
    std::vector<float> position_values, normal_values, uv_values, color_values;
    if (!unpack_attribute(positions, 3, vertex_count, position_values, "POSITION", error)) return false;
    const auto* normals = attribute(source, cgltf_attribute_type_normal);
    if (normals && !unpack_attribute(normals, 3, vertex_count, normal_values, "NORMAL", error)) return false;
    const auto* uvs = attribute(source, cgltf_attribute_type_texcoord);
    if (uvs && !unpack_attribute(uvs, 2, vertex_count, uv_values, "TEXCOORD_0", error)) return false;
    const auto* colors = attribute(source, cgltf_attribute_type_color);
    cgltf_size color_components = colors ? cgltf_num_components(colors->type) : 0;
    if (colors && color_components != 3 && color_components != 4) {
        error = "glTF COLOR_0 must be VEC3 or VEC4";
        return false;
    }
    if (colors && !unpack_attribute(colors, color_components, vertex_count, color_values, "COLOR_0", error)) return false;
    if (vertex_count > static_cast<cgltf_size>(UINT32_MAX)) { error = "glTF primitive exceeds Proteus vertex limits"; return false; }

    surface.positions.reserve(static_cast<std::size_t>(vertex_count));
    for (cgltf_size i = 0; i < vertex_count; ++i) {
        const auto base = static_cast<std::size_t>(i);
        surface.positions.push_back({position_values[base * 3], position_values[base * 3 + 1], position_values[base * 3 + 2]});
        if (normals) surface.normals.push_back({normal_values[base * 3], normal_values[base * 3 + 1], normal_values[base * 3 + 2]});
        if (uvs) surface.uvs.push_back({uv_values[base * 2], uv_values[base * 2 + 1]});
        if (colors) {
            const auto color_base = base * static_cast<std::size_t>(color_components);
            surface.colors.push_back({color_values[color_base], color_values[color_base + 1],
                color_values[color_base + 2], color_components == 4 ? color_values[color_base + 3] : 1.f});
        }
    }
    if (source->indices) {
        const auto index_count = source->indices->count;
        if (index_count > static_cast<cgltf_size>(SIZE_MAX / sizeof(uint32_t))) { error = "glTF index accessor is too large"; return false; }
        surface.indices.resize(static_cast<std::size_t>(index_count));
        const auto unpacked = cgltf_accessor_unpack_indices(source->indices, surface.indices.data(), sizeof(uint32_t), index_count);
        if (unpacked != index_count) { error = "could not unpack glTF index accessor"; return false; }
    } else {
        surface.indices.resize(static_cast<std::size_t>(vertex_count));
        for (cgltf_size i = 0; i < vertex_count; ++i) surface.indices[static_cast<std::size_t>(i)] = static_cast<uint32_t>(i);
    }
    if (source->type == cgltf_primitive_type_triangle_strip || source->type == cgltf_primitive_type_triangle_fan) {
        const auto strip_or_fan = std::move(surface.indices);
        if (strip_or_fan.size() < 3) { error = "glTF strip/fan primitive has fewer than three indices"; return false; }
        surface.indices.clear();
        surface.indices.reserve((strip_or_fan.size() - 2) * 3);
        for (std::size_t i = 2; i < strip_or_fan.size(); ++i) {
            if (source->type == cgltf_primitive_type_triangle_fan) {
                surface.indices.insert(surface.indices.end(), {strip_or_fan[0], strip_or_fan[i - 1], strip_or_fan[i]});
            } else if ((i & 1u) == 0) {
                surface.indices.insert(surface.indices.end(), {strip_or_fan[i - 2], strip_or_fan[i - 1], strip_or_fan[i]});
            } else {
                surface.indices.insert(surface.indices.end(), {strip_or_fan[i - 1], strip_or_fan[i - 2], strip_or_fan[i]});
            }
        }
    }
    if (surface.indices.size() % 3 != 0) { error = "glTF triangle index count is not divisible by three"; return false; }
    for (const auto index : surface.indices) {
        if (index >= vertex_count) { error = "glTF index references a vertex outside POSITION"; return false; }
    }
    if (source->material) surface.material = static_cast<int32_t>(cgltf_material_index(data, source->material));
    return true;
}

void append_scene_node(const cgltf_node* source, int32_t parent, const cgltf_data* data,
                       Model& model, std::size_t depth, std::unordered_set<const cgltf_node*>& visited) {
    if (depth > 128) throw std::runtime_error("glTF scene hierarchy exceeds 128 levels");
    if (!visited.insert(source).second) throw std::runtime_error("glTF scene hierarchy contains a cycle or duplicate parent");
    if (model.nodes.size() >= 10000) throw std::runtime_error("glTF scene exceeds the 10000-node import limit");
    Node node;
    node.name = display_name(source->name, "Node");
    node.parent = parent;
    node.mesh = source->mesh ? static_cast<int32_t>(cgltf_mesh_index(data, source->mesh)) : -1;
    cgltf_node_transform_local(source, node.local_matrix.data());
    for (const auto value : node.local_matrix)
        if (!std::isfinite(value)) throw std::runtime_error("glTF node transform contains non-finite values");
    const auto index = static_cast<int32_t>(model.nodes.size());
    model.nodes.push_back(std::move(node));
    for (cgltf_size i = 0; i < source->children_count; ++i)
        append_scene_node(source->children[i], index, data, model, depth + 1, visited);
}

} // namespace

static bool load_impl(const std::string& path, Model& destination, std::string& error) {
    error.clear();
    cgltf_options options{};
#if defined(PROTEUS_GLTF_SDL2_IO)
    options.file.read = read_file;
    options.file.release = release_file;
#endif
    cgltf_data* raw = nullptr;
    const auto parse_result = cgltf_parse_file(&options, path.c_str(), &raw);
    DataPtr data(raw);
    if (parse_result != cgltf_result_success || !data) {
        error = "cgltf parse failed";
        return false;
    }
    const auto asset_root = path_directory(path);
    for (cgltf_size i = 0; i < data->buffers_count; ++i) {
        const auto* uri = data->buffers[i].uri;
        if (uri && std::string(uri).rfind("data:", 0) != 0) {
            if (!safe_external_uri(asset_root, uri, nullptr, error)) return false;
        }
    }
    for (cgltf_size i = 0; i < data->images_count; ++i) {
        const auto* uri = data->images[i].uri;
        if (uri && std::string(uri).rfind("data:", 0) != 0) {
            if (!safe_external_uri(asset_root, uri, nullptr, error)) return false;
        }
    }
    const auto buffer_result = cgltf_load_buffers(&options, data.get(), path.c_str());
    if (buffer_result != cgltf_result_success) {
        error = "cgltf buffer loading failed";
        return false;
    }
    const auto validate_result = cgltf_validate(data.get());
    if (validate_result != cgltf_result_success) {
        error = "cgltf validation failed";
        return false;
    }
    if (data->extensions_required_count > 0) {
        error = "glTF asset requires extensions not implemented by this importer: ";
        for (cgltf_size i = 0; i < data->extensions_required_count; ++i) {
            if (i) error += ", ";
            error += data->extensions_required[i];
        }
        return false;
    }

    Model imported;
    imported.meshes.reserve(data->meshes_count);
    for (cgltf_size i = 0; i < data->meshes_count; ++i) {
        const auto& source = data->meshes[i];
        MeshResource mesh;
        mesh.name = display_name(source.name, "Mesh");
        for (cgltf_size p = 0; p < source.primitives_count; ++p) {
            Primitive primitive;
            std::string primitive_error;
            if (!import_primitive(&source.primitives[p], data.get(), primitive, primitive_error)) {
                if (source.primitives[p].type == cgltf_primitive_type_triangles ||
                    source.primitives[p].type == cgltf_primitive_type_triangle_strip ||
                    source.primitives[p].type == cgltf_primitive_type_triangle_fan) {
                    error = "mesh '" + mesh.name + "': " + primitive_error;
                    return false;
                }
                imported.warnings.push_back("mesh '" + mesh.name + "': " + primitive_error);
                continue;
            }
            mesh.primitives.push_back(std::move(primitive));
        }
        imported.meshes.push_back(std::move(mesh));
    }

    imported.materials.reserve(data->materials_count);
    for (cgltf_size i = 0; i < data->materials_count; ++i) {
        const auto& source = data->materials[i];
        MaterialResource material;
        material.name = display_name(source.name, "Material");
        if (source.has_pbr_metallic_roughness) {
            const auto& pbr = source.pbr_metallic_roughness;
            material.base_color = {pbr.base_color_factor[0], pbr.base_color_factor[1],
                pbr.base_color_factor[2], pbr.base_color_factor[3]};
            material.metallic = pbr.metallic_factor;
            material.roughness = pbr.roughness_factor;
            const auto* image = pbr.base_color_texture.texture
                ? pbr.base_color_texture.texture->image : nullptr;
            if (image && image->uri) {
                if (std::string(image->uri).rfind("data:", 0) == 0) {
                    std::string image_error;
                    if (!decode_data_image(image->uri, material.base_color_image_mime_type,
                            material.base_color_image_data, image_error)) {
                        error = "material '" + material.name + "' embedded base-color image: " + image_error;
                        return false;
                    }
                } else {
                    std::string resolved;
                    std::string uri_error;
                    if (!safe_external_uri(asset_root, image->uri, &resolved, uri_error)) {
                        error = "material '" + material.name + "' base-color image: " + uri_error;
                        return false;
                    }
                    material.base_color_image = std::move(resolved);
                }
            } else if (image && image->buffer_view) {
                std::string image_error;
                if (!copy_buffer_view_image(image, material.base_color_image_mime_type,
                        material.base_color_image_data, image_error)) {
                    error = "material '" + material.name + "' embedded base-color image: " + image_error;
                    return false;
                }
            } else if (image) {
                error = "material '" + material.name + "' base-color image has no URI or buffer view";
                return false;
            }
        }
        imported.materials.push_back(std::move(material));
    }

    const cgltf_scene* scene = data->scene;
    if (!scene && data->scenes_count > 0) scene = &data->scenes[0];
    std::unordered_set<const cgltf_node*> visited;
    if (scene) {
        for (cgltf_size i = 0; i < scene->nodes_count; ++i)
            append_scene_node(scene->nodes[i], -1, data.get(), imported, 0, visited);
    } else {
        for (cgltf_size i = 0; i < data->nodes_count; ++i)
            if (!data->nodes[i].parent) append_scene_node(&data->nodes[i], -1, data.get(), imported, 0, visited);
    }
    for (cgltf_size i = 0; i < data->animations_count; ++i)
        imported.warnings.push_back("animation '" + display_name(data->animations[i].name, "Animation") + "' was not imported");
    for (cgltf_size i = 0; i < data->skins_count; ++i)
        imported.warnings.push_back("skin '" + display_name(data->skins[i].name, "Skin") + "' was not imported");
    destination = std::move(imported);
    return true;
}

bool load(const std::string& path, Model& destination, std::string& error) {
    try {
        return load_impl(path, destination, error);
    } catch (const std::exception& exception) {
        error = std::string("glTF import failed: ") + exception.what();
        return false;
    } catch (...) {
        error = "glTF import failed due to an unknown error";
        return false;
    }
}

} // namespace proteus::gltf
