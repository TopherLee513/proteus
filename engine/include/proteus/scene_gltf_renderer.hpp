#pragma once

#include <proteus/gfx.h>
#include <proteus/scene.hpp>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace proteus {

/** Draw static glTF MeshInstance3D nodes through the selected Proteus::gfx device.
 * The renderer borrows the device and owns cached imported meshes and textures;
 * destroy or clear it before destroying that device.
 * Callers may supply a column-major view-projection matrix or use the first
 * visible Camera3D. The caller owns clear/present.
 * Backends without depth testing receive visible mesh instances in
 * far-to-near clip-depth order; this painter fallback is approximate for
 * intersecting geometry and transparency.
 * Base-color images may be external files or embedded bytes (a data URI or a
 * glTF buffer view) when SDL2_image is available. Visible directional lights
 * use a Lambert compatibility model with a fixed ambient floor.
 * Skinning, animation, morph targets, and metallic-roughness PBR are not
 * implemented. The selected graphics backend reports its own draw limitations.
 */
class SceneGltfRenderer {
public:
    explicit SceneGltfRenderer(ProteusGfxDevice* device);
    ~SceneGltfRenderer();
    SceneGltfRenderer(const SceneGltfRenderer&) = delete;
    SceneGltfRenderer& operator=(const SceneGltfRenderer&) = delete;

    /** Load/cache and draw visible MeshInstance3D descendants. Returns false
     * with a diagnostic for invalid matrices, unsupported assets, or backend
     * failures. An empty mesh path is skipped.
     */
    bool draw(const Node& root, const float view_projection_column_major[16],
              std::string& error);

    /** Draw using the first visible Camera3D in the scene tree. The camera's
     * global transform, perspective fields, and device dimensions determine
     * the view-projection matrix. Returns false if no valid camera exists.
     */
    bool draw(const Node& root, std::string& error);

    /** Release all cached target resources while the borrowed device is alive. */
    void clear();

private:
    struct Asset;
    struct Light;
    bool draw_node(const Node& node, const float view_projection[16],
                   bool ancestors_visible, const std::vector<Light>& lights,
                   std::string& error);
    bool draw_instance(const MeshInstance3D& instance, const float view_projection[16],
                       const std::vector<Light>& lights, std::string& error);
    void collect_lights(const Node& node, bool ancestors_visible,
                        std::vector<Light>& lights) const;
    Asset* asset_for(const std::string& path, std::string& error);

    ProteusGfxDevice* device_ = nullptr;
    std::unordered_map<std::string, std::unique_ptr<Asset>> assets_;
    std::vector<Light> lights_;
};

} // namespace proteus
