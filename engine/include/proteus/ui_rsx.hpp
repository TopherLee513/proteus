#ifndef PROTEUS_UI_RSX_HPP
#define PROTEUS_UI_RSX_HPP

#include <proteus/gfx_rsx.h>
#include <proteus/scene.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace proteus {

/** Draw the scene UI subset into an application-owned PS3 RSX surface.
 *
 * The application owns the RSX context, pipeline, display/depth surface,
 * frame lifecycle, and viewport dimensions. `draw` changes RSX viewport,
 * scissor, and blend state and does not restore previous state. ScrollBox clips
 * and offsets children and draws its optional scrollbars. Panels, Buttons,
 * CheckBoxes, LineEdits, TextureRects, ItemLists, and Labels are supported.
 * Text requires SDL2_ttf and an
 * explicit `set_font`; image decoding uses the installed Proteus image port.
 * Destroy this object before its context, pipeline, or SDL2_ttf session.
 */
class RsxUiRenderer {
public:
    RsxUiRenderer(void* rsx_context, ProteusGfxRsxPipeline* pipeline,
                  uint32_t width, uint32_t height);
    ~RsxUiRenderer();
    RsxUiRenderer(const RsxUiRenderer&) = delete;
    RsxUiRenderer& operator=(const RsxUiRenderer&) = delete;

    bool set_font(const std::string& path, int point_size, std::string& error);
    bool draw(const Node& root, std::string& error);
    void clear();

private:
    struct Key {
        const Node* node = nullptr;
        uint8_t part = 0;
        bool operator==(const Key& other) const noexcept {
            return node == other.node && part == other.part;
        }
    };
    struct KeyHash {
        std::size_t operator()(const Key& key) const noexcept;
    };
    struct MeshEntry {
        ProteusGfxRsxMesh* mesh = nullptr;
        ProteusGfxVertex3D vertices[4]{};
    };
    struct TextureEntry {
        std::string key;
        ProteusGfxRsxTexture* texture = nullptr;
        int width = 0;
        int height = 0;
        bool text = false;
    };

    bool draw_quad(const Node* node, uint8_t part, const Rect2& rectangle,
                   const Color& color, const TextureEntry* texture,
                   const Rect2* clip, std::string& error);
    TextureEntry* load_texture(const Node* node, const std::string& path,
                               std::string& error);
    TextureEntry* load_text(const Node* node, const std::string& text,
                            std::string& error, uint8_t cache_slot = 2);
    void prune(const std::unordered_set<Key, KeyHash>& seen_meshes,
               const std::unordered_set<Key, KeyHash>& seen_textures);

    void* context_ = nullptr;
    ProteusGfxRsxPipeline* pipeline_ = nullptr;
    uint32_t width_ = 0;
    uint32_t height_ = 0;
    std::unordered_map<Key, MeshEntry, KeyHash> meshes_;
    std::unordered_map<Key, TextureEntry, KeyHash> textures_;
    std::vector<Rect2> clip_stack_;
    std::string font_path_;
    int font_size_ = 0;
};

} // namespace proteus

#endif
