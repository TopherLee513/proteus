#ifndef PROTEUS_UI_GX_HPP
#define PROTEUS_UI_GX_HPP

#include <proteus/gfx_gx.h>
#include <proteus/scene.hpp>

#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace proteus {

/** Native GameCube/Wii GX renderer for the supported 2D Control subset.
 *
 * Draws Panel, Button, CheckBox, Label, LineEdit, TextureRect, TabContainer,
 * and ScrollBox nodes. Images and text are available when their optional Engine
 * decoders are linked. The application owns libogc/GX initialization,
 * framebuffer dimensions, frame lifecycle, and presentation. Drawing changes
 * GX state and does not restore the caller's state. Destroy this renderer
 * before shutting down GX or SDL2_ttf.
 */
class GxUiRenderer {
public:
    GxUiRenderer(uint32_t framebuffer_width, uint32_t framebuffer_height);
    ~GxUiRenderer();
    GxUiRenderer(const GxUiRenderer&) = delete;
    GxUiRenderer& operator=(const GxUiRenderer&) = delete;

    /** Open an optional SDL2_ttf font used by Label/Button/CheckBox text. */
    bool set_font(const std::string& path, int point_size, std::string& error);
    /** Draw visible supported controls and their active descendants. */
    bool draw(const Node& root, std::string& error);
    /** Release cached GX textures and meshes without closing the selected font. */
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
    struct TextureEntry {
        std::string source;
        ProteusGfxGxTexture* texture = nullptr;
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
                            bool wrap, uint32_t wrap_width, std::string& error,
                            uint8_t cache_slot = 1);
    void prune(const std::unordered_set<Key, KeyHash>& seen);

    uint32_t width_ = 0;
    uint32_t height_ = 0;
    std::unordered_map<Key, TextureEntry, KeyHash> textures_;
    std::vector<Rect2> clip_stack_;
    std::string font_path_;
    int font_size_ = 0;
};

} // namespace proteus

#endif
