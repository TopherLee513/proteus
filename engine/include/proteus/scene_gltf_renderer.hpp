#pragma once

#include <proteus/gfx.h>
#include <proteus/scene.hpp>

#include <memory>
#include <string>
#include <unordered_map>

namespace proteus {

/** Draw static glTF MeshInstance3D nodes through the selected Proteus::gfx device.
 * The renderer borrows the device and owns cached imported meshes and textures;
 * destroy or clear it before destroying that device.
 * Its view-projection matrix is column-major; the caller owns clear/present.
 * Skinning, animation, morph targets, embedded images, and lighting are not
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

    /** Release all cached target resources while the borrowed device is alive. */
    void clear();

private:
    struct Asset;
    bool draw_node(const Node& node, const float view_projection[16],
                   bool ancestors_visible, std::string& error);
    Asset* asset_for(const std::string& path, std::string& error);

    ProteusGfxDevice* device_ = nullptr;
    std::unordered_map<std::string, std::unique_ptr<Asset>> assets_;
};

} // namespace proteus
