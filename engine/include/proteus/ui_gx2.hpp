#ifndef PROTEUS_UI_GX2_HPP
#define PROTEUS_UI_GX2_HPP

#include <proteus/gfx_gx2.h>
#include <proteus/scene.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace proteus {

/** Native Wii U GX2 renderer for the 2D scene UI subset.
 *
 * The application owns WHBGfx/GX2 initialization, the current TV or DRC
 * display pass, and the loaded/prepared color and textured shader groups.
 * Draw only while the requested display is bound by
 * proteus_gfx_gx2_wiiu_begin_display(). ScrollBox clips and offsets children
 * and draws its optional scrollbars. Panels, Buttons, CheckBoxes, LineEdits,
 * TextureRects, and ItemLists are drawn. Text requires an opened SDL2_ttf
 * port and set_font().
 *
 * Resources are cached by scene-node address and refreshed when their
 * geometry, color, text, or resource path changes. Destroy the renderer before
 * shutting down GX2, WHBGfx, or SDL2_ttf.
 */
class Gx2UiRenderer {
public:
    Gx2UiRenderer(void* color_shader_group, void* textured_shader_group);
    ~Gx2UiRenderer();
    Gx2UiRenderer(const Gx2UiRenderer&) = delete;
    Gx2UiRenderer& operator=(const Gx2UiRenderer&) = delete;

    bool set_font(const std::string& path, int point_size, std::string& error);
    bool draw(const Node& root, SceneDisplayTarget display, std::string& error);
    void clear();

private:
    struct MeshKey {
        const Node* node = nullptr;
        uint8_t part = 0;
        SceneDisplayTarget display = SceneDisplayTarget::Primary;
        bool operator==(const MeshKey& other) const noexcept {
            return node == other.node && part == other.part && display == other.display;
        }
    };
    struct MeshKeyHash {
        size_t operator()(const MeshKey& key) const noexcept;
    };
    struct MeshEntry {
        ProteusGfxGx2Mesh* mesh = nullptr;
        std::array<ProteusGfxVertex3D, 4> vertices{};
    };
    struct TextureEntry {
        std::string key;
        ProteusGfxGx2Texture* texture = nullptr;
        int width = 0;
        int height = 0;
        bool text = false;
    };

    bool draw_quad(const Node* node, uint8_t part, const Rect2& rectangle,
                   const Color& color, const TextureEntry* texture,
                   const Rect2* clip, uint32_t width, uint32_t height,
                   SceneDisplayTarget display,
                   std::string& error);
    TextureEntry* load_texture(const Node* node, const std::string& path,
                               SceneDisplayTarget display, std::string& error);
    TextureEntry* load_text(const Node* node, const std::string& text,
                            SceneDisplayTarget display, std::string& error,
                            uint8_t cache_slot = 2);
    void prune(const std::unordered_set<MeshKey, MeshKeyHash>& seen_meshes,
               const std::unordered_set<MeshKey, MeshKeyHash>& seen_textures,
               SceneDisplayTarget display);

    void* color_shader_group_ = nullptr;
    void* textured_shader_group_ = nullptr;
    std::unordered_map<MeshKey, MeshEntry, MeshKeyHash> meshes_;
    std::unordered_map<MeshKey, TextureEntry, MeshKeyHash> textures_;
    std::vector<Rect2> clip_stack_;
    std::string font_path_;
    int font_size_ = 0;
};

} // namespace proteus

#endif
