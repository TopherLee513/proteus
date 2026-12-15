#pragma once

#include <proteus/types.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace proteus::gltf {

/** A glTF mesh primitive converted to Proteus CPU-side vertex/index arrays. */
struct Primitive {
    MeshSurface surface;
};

/** Mesh with one or more triangle primitives. */
struct MeshResource {
    std::string name;
    std::vector<Primitive> primitives;
};

/** Initial metallic-roughness material fields understood by the importer. */
struct MaterialResource {
    std::string name;
    Color base_color;
    real_t metallic = 1.0f;
    real_t roughness = 1.0f;
    std::string base_color_image;
    std::string base_color_image_mime_type;
    std::vector<uint8_t> base_color_image_data;
};

/** Flattened node reference preserving local transform and parent identity. */
struct Node {
    std::string name;
    int32_t parent = -1;
    int32_t mesh = -1;
    std::array<real_t, 16> local_matrix{};
};

/** Imported static glTF scene. Skinning and animation are not imported yet. */
struct Model {
    std::vector<Node> nodes;
    std::vector<MeshResource> meshes;
    std::vector<MaterialResource> materials;
    std::vector<std::string> warnings;
};

/**
 * Parse, load, and validate a glTF 2.0 `.gltf` or `.glb` asset, then unpack
 * supported triangle mesh attributes into Proteus-owned arrays. External
 * buffer and base-color image paths must remain within the asset directory.
 * The destination is replaced only on success.
 *
 * Supported mesh data: triangle primitives, POSITION, NORMAL, TEXCOORD_0,
 * COLOR_0, and indices. Materials expose base-color factor and an external
 * base-color image URI or embedded image bytes (data URI or buffer view).
 * PBR rendering, animation, skinning,
 * morph targets, and non-triangle primitives are not supported by this slice.
 */
bool load(const std::string& path, Model& destination, std::string& error);

} // namespace proteus::gltf
