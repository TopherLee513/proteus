#include <proteus/ui_gx2.hpp>

#include <proteus/image.h>
#include <proteus/ttf.h>

#include "text_metrics.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <utility>

namespace proteus {
namespace {

uint8_t channel(real_t value) {
    return static_cast<uint8_t>(std::max(0.0f, std::min(1.0f, value)) * 255.0f + 0.5f);
}

void add_node_offset(const Node& node, Vector2& offset) {
    if (const auto* ui = node_cast<NodeUI>(&node)) offset = offset + ui->position;
    else if (const auto* node2d = node_cast<Node2D>(&node)) offset = offset + node2d->position;
}

const Theme* inherited_theme(const Node& node) {
    for (const Node* owner = &node; owner; owner = owner->parent())
        if (const auto* control = node_cast<NodeUI>(owner); control && control->theme)
            return control->theme.get();
    return nullptr;
}

ProteusGfxGx2RenderState display_state(uint32_t width, uint32_t height,
                                       uint32_t sx, uint32_t sy,
                                       uint32_t sw, uint32_t sh) {
    ProteusGfxGx2RenderState state{};
    state.viewport_width = static_cast<float>(width);
    state.viewport_height = static_cast<float>(height);
    state.viewport_far_z = 1.0f;
    state.scissor_x = sx;
    state.scissor_y = sy;
    state.scissor_width = std::max(1u, sw);
    state.scissor_height = std::max(1u, sh);
    state.alpha_blend = 1;
    return state;
}

bool intersect_rect(const Rect2& a, const Rect2& b, Rect2& result) {
    const real_t left = std::max(a.position.x, b.position.x);
    const real_t top = std::max(a.position.y, b.position.y);
    const real_t right = std::min(a.position.x + a.size.x, b.position.x + b.size.x);
    const real_t bottom = std::min(a.position.y + a.size.y, b.position.y + b.size.y);
    if (right <= left || bottom <= top) return false;
    result = {{left, top}, {right - left, bottom - top}};
    return true;
}

const char* gx2_error(ProteusGfxGx2Result result) {
    switch (result) {
        case PROTEUS_GFX_GX2_OK: return "success";
        case PROTEUS_GFX_GX2_INVALID_ARGUMENT: return "invalid GX2 UI argument";
        case PROTEUS_GFX_GX2_INVALID_SHADER_GROUP: return "invalid or unprepared GX2 UI shader group";
        case PROTEUS_GFX_GX2_OUT_OF_MEMORY: return "GX2 UI resource budget exhausted";
        case PROTEUS_GFX_GX2_RESOURCE_ERROR: return "GX2 UI resource allocation failed";
        case PROTEUS_GFX_GX2_UNSUPPORTED: return "GX2 UI operation unsupported";
        case PROTEUS_GFX_GX2_INVALID_STATE: return "GX2 UI called outside a valid display pass";
    }
    return "unknown GX2 UI error";
}

} // namespace

size_t Gx2UiRenderer::MeshKeyHash::operator()(const MeshKey& key) const noexcept {
    const auto address = reinterpret_cast<uintptr_t>(key.node);
    return static_cast<size_t>((address >> 4u) ^ (address << 7u) ^ key.part ^
                               (static_cast<uintptr_t>(key.display) << 3u));
}

Gx2UiRenderer::Gx2UiRenderer(void* color_group, void* textured_group)
    : color_shader_group_(color_group), textured_shader_group_(textured_group) {}

Gx2UiRenderer::~Gx2UiRenderer() {
    clear();
#if PROTEUS_GX2_UI_HAS_TTF
    if (font_size_ > 0) proteus_ttf_close();
#endif
}

bool Gx2UiRenderer::set_font(const std::string& path, int point_size, std::string& error) {
#if PROTEUS_GX2_UI_HAS_TTF
    if (path.empty() || point_size <= 0) {
        error = "GX2 UI font path and point size must be valid";
        return false;
    }
    for (auto iterator = textures_.begin(); iterator != textures_.end();) {
        if (iterator->second.text) {
            if (iterator->second.texture) proteus_gfx_gx2_texture_destroy(iterator->second.texture);
            iterator = textures_.erase(iterator);
        } else ++iterator;
    }
    if (font_size_ > 0) proteus_ttf_close();
    font_size_ = 0;
    if (proteus_ttf_open(path.c_str(), point_size) != 0) {
        error = proteus_ttf_error();
        return false;
    }
    font_path_ = path;
    font_size_ = point_size;
    error.clear();
    return true;
#else
    (void)path;
    (void)point_size;
    error = "SDL2_ttf is unavailable for the GX2 UI target";
    return false;
#endif
}

bool Gx2UiRenderer::draw_quad(const Node* node, uint8_t part, const Rect2& rectangle,
                              const Color& color, const TextureEntry* texture,
                              const Rect2* clip, uint32_t width, uint32_t height,
                              SceneDisplayTarget display,
                              std::string& error) {
    if (!node || rectangle.size.x <= 0 || rectangle.size.y <= 0 ||
        !std::isfinite(rectangle.position.x) || !std::isfinite(rectangle.position.y) ||
        !std::isfinite(rectangle.size.x) || !std::isfinite(rectangle.size.y)) return true;
    Rect2 effective_clip{{0, 0}, {static_cast<real_t>(width), static_cast<real_t>(height)}};
    if (clip && !intersect_rect(effective_clip, *clip, effective_clip)) return true;
    if (!clip_stack_.empty() && !intersect_rect(effective_clip, clip_stack_.back(), effective_clip)) return true;
    const uint32_t sx = static_cast<uint32_t>(std::max(0.0f, effective_clip.position.x));
    const uint32_t sy = static_cast<uint32_t>(std::max(0.0f, effective_clip.position.y));
    const uint32_t sw = static_cast<uint32_t>(std::max(0.0f, effective_clip.size.x));
    const uint32_t sh = static_cast<uint32_t>(std::max(0.0f, effective_clip.size.y));
    auto state = display_state(width, height, sx, sy, sw, sh);
    const auto state_result = proteus_gfx_gx2_set_render_state(&state);
    if (state_result != PROTEUS_GFX_GX2_OK) {
        error = gx2_error(state_result);
        return false;
    }

    const float x0 = 2.0f * rectangle.position.x / static_cast<float>(width) - 1.0f;
    const float x1 = 2.0f * (rectangle.position.x + rectangle.size.x) / static_cast<float>(width) - 1.0f;
    const float y0 = 1.0f - 2.0f * rectangle.position.y / static_cast<float>(height);
    const float y1 = 1.0f - 2.0f * (rectangle.position.y + rectangle.size.y) / static_cast<float>(height);
    std::array<ProteusGfxVertex3D, 4> vertices{};
    const float positions[4][2] = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
    const float uvs[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    for (size_t i = 0; i < vertices.size(); ++i) {
        vertices[i].x = positions[i][0];
        vertices[i].y = positions[i][1];
        vertices[i].z = 0.0f;
        vertices[i].u = texture ? uvs[i][0] : 0.0f;
        vertices[i].v = texture ? uvs[i][1] : 0.0f;
        vertices[i].rgba[0] = channel(color.r);
        vertices[i].rgba[1] = channel(color.g);
        vertices[i].rgba[2] = channel(color.b);
        vertices[i].rgba[3] = channel(color.a);
    }

    const MeshKey key{node, part, display};
    auto found = meshes_.find(key);
    if (found == meshes_.end() ||
        std::memcmp(found->second.vertices.data(), vertices.data(), sizeof(vertices)) != 0) {
        if (found != meshes_.end()) {
            proteus_gfx_gx2_mesh_destroy(found->second.mesh);
            meshes_.erase(found);
        }
        static const uint32_t indices[] = {0, 1, 2, 0, 2, 3};
        MeshEntry entry;
        const auto created = proteus_gfx_gx2_mesh_create(vertices.data(), 4, indices, 6, &entry.mesh);
        if (created != PROTEUS_GFX_GX2_OK) {
            error = gx2_error(created);
            return false;
        }
        entry.vertices = vertices;
        found = meshes_.emplace(key, std::move(entry)).first;
    }

    ProteusGfxGx2Result result = texture
        ? proteus_gfx_gx2_draw_mesh_textured_clip(textured_shader_group_, found->second.mesh,
                                                  texture->texture)
        : proteus_gfx_gx2_draw_mesh_clip(color_shader_group_, found->second.mesh);
    if (result != PROTEUS_GFX_GX2_OK) {
        error = gx2_error(result);
        return false;
    }
    return true;
}

Gx2UiRenderer::TextureEntry* Gx2UiRenderer::load_texture(
    const Node* node, const std::string& path, SceneDisplayTarget display,
    std::string& error) {
#if PROTEUS_GX2_UI_HAS_IMAGE
    const MeshKey key{node, 2, display};
    auto found = textures_.find(key);
    if (found != textures_.end() && !found->second.text && found->second.key == path)
        return &found->second;
    if (found != textures_.end()) {
        if (found->second.texture) proteus_gfx_gx2_texture_destroy(found->second.texture);
        textures_.erase(found);
    }
    ProteusImage image{};
    if (proteus_image_load(path.c_str(), &image) != 0) {
        error = proteus_image_error();
        return nullptr;
    }
    TextureEntry entry;
    entry.key = path;
    entry.width = image.width;
    entry.height = image.height;
    const auto result = proteus_gfx_gx2_texture_create_rgba8(
        image.rgba, static_cast<uint32_t>(image.width), static_cast<uint32_t>(image.height),
        static_cast<uint32_t>(image.width) * 4u, &entry.texture);
    proteus_image_free(&image);
    if (result != PROTEUS_GFX_GX2_OK) {
        error = gx2_error(result);
        return nullptr;
    }
    return &textures_.emplace(key, std::move(entry)).first->second;
#else
    (void)node;
    (void)path;
    (void)display;
    error = "PNG/JPEG image decoder is unavailable for the GX2 UI target";
    return nullptr;
#endif
}

Gx2UiRenderer::TextureEntry* Gx2UiRenderer::load_text(
    const Node* node, const std::string& text, SceneDisplayTarget display,
    std::string& error, uint8_t cache_slot) {
#if PROTEUS_GX2_UI_HAS_TTF
    if (font_size_ <= 0) {
        error = "GX2 UI text requires set_font() before drawing labels or button captions";
        return nullptr;
    }
    const std::string text_key = font_path_ + "#" + std::to_string(font_size_) + ":" + text;
    const MeshKey texture_key{node, cache_slot, display};
    auto found = textures_.find(texture_key);
    if (found != textures_.end() && found->second.text && found->second.key == text_key)
        return &found->second;
    if (found != textures_.end()) {
        if (found->second.texture) proteus_gfx_gx2_texture_destroy(found->second.texture);
        textures_.erase(found);
    }
    ProteusImage image{};
    if (proteus_ttf_render(text.c_str(), &image) != 0) {
        error = proteus_ttf_error();
        return nullptr;
    }
    TextureEntry entry;
    entry.key = text_key;
    entry.width = image.width;
    entry.height = image.height;
    entry.text = true;
    const auto result = proteus_gfx_gx2_texture_create_rgba8(
        image.rgba, static_cast<uint32_t>(image.width), static_cast<uint32_t>(image.height),
        static_cast<uint32_t>(image.width) * 4u, &entry.texture);
    proteus_image_free(&image);
    if (result != PROTEUS_GFX_GX2_OK) {
        error = gx2_error(result);
        return nullptr;
    }
    return &textures_.emplace(texture_key, std::move(entry)).first->second;
#else
    (void)node;
    (void)text;
    (void)display;
    (void)cache_slot;
    error = "SDL2_ttf is unavailable for the GX2 UI target";
    return nullptr;
#endif
}

bool Gx2UiRenderer::draw(const Node& root, SceneDisplayTarget display, std::string& error) {
    if (display != SceneDisplayTarget::Primary && display != SceneDisplayTarget::WiiUGamePad) {
        error = "Unknown GX2 scene display target";
        return false;
    }
    if (!color_shader_group_ || !textured_shader_group_) {
        error = "GX2 UI requires prepared color and textured shader groups";
        return false;
    }
    const auto native_display = display == SceneDisplayTarget::WiiUGamePad
        ? PROTEUS_GFX_GX2_WIIU_GAMEPAD : PROTEUS_GFX_GX2_WIIU_TV;
    uint32_t width = 0, height = 0;
    const auto dimensions = proteus_gfx_gx2_wiiu_display_size(native_display, &width, &height);
    if (dimensions != PROTEUS_GFX_GX2_OK || !width || !height) {
        error = gx2_error(dimensions);
        return false;
    }

    std::unordered_set<MeshKey, MeshKeyHash> seen_meshes;
    std::unordered_set<MeshKey, MeshKeyHash> seen_textures;
    clip_stack_.clear();
    bool ok = true;
    auto visit = [&](auto&& self, const Node& node, Vector2 parent_position,
                     Vector2 parent_size, bool in_gamepad, bool is_root) -> void {
        if (!ok || !node.visible) return;
        if (node_cast<WiiUGamePadViewport>(&node)) {
            if (display == SceneDisplayTarget::Primary || in_gamepad) return;
            const Vector2 viewport{static_cast<real_t>(width), static_cast<real_t>(height)};
            for (std::size_t index = 0; index < node.children().size(); ++index)
                if (scene_child_is_active(node, index)) self(self, *node.children()[index], {}, viewport, true, false);
            return;
        }
        if (display == SceneDisplayTarget::WiiUGamePad && !in_gamepad) {
            for (std::size_t index = 0; index < node.children().size(); ++index)
                if (scene_child_is_active(node, index))
                    self(self, *node.children()[index], parent_position, parent_size, false, false);
            return;
        }

        const Theme* theme = inherited_theme(node);

        Vector2 position = parent_position;
        Vector2 child_size = parent_size;
        if (const auto* ui = node_cast<NodeUI>(&node)) {
            const auto rectangle = resolve_control_rect(*ui, parent_position, parent_size);
            position = rectangle.position;
            child_size = rectangle.size;
            if (is_root && rectangle.size.x <= 0 && rectangle.size.y <= 0) child_size = parent_size;
            const auto* label_for_size = node_cast<Label>(&node);
            if (ui->enabled && ((rectangle.size.x > 0 && rectangle.size.y > 0) || label_for_size)) {
                if (const auto* color_rect = node_cast<ColorRect>(&node)) {
                    seen_meshes.insert(MeshKey{&node, 0, display});
                    if (!draw_quad(&node, 0, {position, child_size}, color_rect->color,
                                   nullptr, nullptr, width, height, display, error)) {
                        ok = false; return;
                    }
                } else if (const auto* panel = node_cast<Panel>(&node)) {
                    const Color background = theme ? theme->panel_background : panel->background_color;
                    const Color border = theme ? theme->panel_border : panel->border_color;
                    const float border_width = std::max(0.0f, theme ? theme->border_width : panel->border_width);
                    seen_meshes.insert(MeshKey{&node, 0, display});
                    if (!draw_quad(&node, 0, Rect2{position, child_size}, background, nullptr,
                                   nullptr, width, height, display, error)) { ok = false; return; }
                    const float horizontal = std::min(border_width, child_size.y * 0.5f);
                    const float vertical = std::min(border_width, child_size.x * 0.5f);
                    const Rect2 edges[] = {
                        {position, {child_size.x, horizontal}},
                        {{position.x, position.y + child_size.y - horizontal}, {child_size.x, horizontal}},
                        {position, {vertical, child_size.y}},
                        {{position.x + child_size.x - vertical, position.y}, {vertical, child_size.y}}
                    };
                    for (uint8_t edge = 0; border_width > 0 && edge < 4; ++edge) {
                        const auto part = static_cast<uint8_t>(1 + edge);
                        seen_meshes.insert(MeshKey{&node, part, display});
                        if (!draw_quad(&node, part, edges[edge], border, nullptr, nullptr,
                                       width, height, display, error)) { ok = false; return; }
                    }
                } else if (const auto* texture_rect = node_cast<TextureRect>(&node)) {
                    if (!texture_rect->texture_path.empty()) {
                        auto* texture = load_texture(&node, texture_rect->texture_path, display, error);
                        if (!texture) { ok = false; return; }
                        seen_textures.insert(MeshKey{&node, 2, display});
                        float draw_width = child_size.x, draw_height = child_size.y;
                        const auto aspect = texture_rect->aspect_mode;
                        if (aspect != TextureRect::AspectMode::Ignore && texture->width > 0 && texture->height > 0) {
                            const float sx = draw_width / static_cast<float>(texture->width);
                            const float sy = draw_height / static_cast<float>(texture->height);
                            const float scale = aspect == TextureRect::AspectMode::Cover
                                ? std::max(sx, sy) : std::min(sx, sy);
                            draw_width = static_cast<float>(texture->width) * scale;
                            draw_height = static_cast<float>(texture->height) * scale;
                        }
                        float x = position.x, y = position.y;
                        if (aspect == TextureRect::AspectMode::KeepCentered ||
                            aspect == TextureRect::AspectMode::Cover) {
                            x += (child_size.x - draw_width) * 0.5f;
                            y += (child_size.y - draw_height) * 0.5f;
                        }
                        const Rect2 image_rect{{x, y}, {draw_width, draw_height}};
                        const Rect2 clip_rect{position, child_size};
                        const Rect2* clip = aspect == TextureRect::AspectMode::Cover ? &clip_rect : nullptr;
                        seen_meshes.insert(MeshKey{&node, 0, display});
                        if (!draw_quad(&node, 0, image_rect, Color{1, 1, 1, 1}, texture,
                                       clip, width, height, display, error)) ok = false;
                    }
                } else if (const auto* line_edit = node_cast<LineEdit>(&node)) {
                    const Color fill = theme ? theme->button_normal : Color{0.12f, 0.10f, 0.11f, 1};
                    const Color border = line_edit->focused && theme ? theme->focus
                        : (theme ? theme->panel_border : Color{0.42f, 0.16f, 0.18f, 1});
                    const auto draw_part = [&](uint8_t part, const Rect2& rect, const Color& color,
                                               const TextureEntry* texture, const Rect2* clip) {
                        seen_meshes.insert(MeshKey{&node, part, display});
                        return draw_quad(&node, part, rect, color, texture, clip,
                                         width, height, display, error);
                    };
                    if (!draw_part(20, {position, child_size}, fill, nullptr, nullptr)) {
                        ok = false; return;
                    }
                    const float edge = line_edit->focused ? 2.0f
                        : std::max(1.0f, theme ? theme->border_width : 1.0f);
                    const Rect2 edges[] = {
                        {position, {child_size.x, edge}},
                        {{position.x, position.y + child_size.y - edge}, {child_size.x, edge}},
                        {position, {edge, child_size.y}},
                        {{position.x + child_size.x - edge, position.y}, {edge, child_size.y}}
                    };
                    for (uint8_t index = 0; index < 4; ++index) {
                        if (!draw_part(static_cast<uint8_t>(21 + index), edges[index], border,
                                       nullptr, nullptr)) { ok = false; return; }
                    }
                    const Rect2 content{{position.x + 7, position.y + 2},
                        {std::max(0.0f, child_size.x - 14), std::max(0.0f, child_size.y - 4)}};
                    const bool showing_placeholder = line_edit->text.empty();
                    const std::string& visible_text = showing_placeholder
                        ? line_edit->placeholder : line_edit->text;
                    TextureEntry* text = nullptr;
                    if (!visible_text.empty()) {
                        text = load_text(&node, visible_text, display, error, 250);
                        if (!text) { ok = false; return; }
                        seen_textures.insert(MeshKey{&node, 250, display});
                    }
                    int cursor_pixel = 0;
                    int measured_height = font_size_;
                    if (line_edit->focused && !showing_placeholder) {
                        const auto cursor_byte = ui_detail::utf8_byte_offset(
                            line_edit->text, line_edit->cursor_position);
                        if (!ui_detail::measure_text(line_edit->text.substr(0, cursor_byte),
                                                     cursor_pixel, measured_height, error, font_size_)) {
                            ok = false; return;
                        }
                    }
                    const float scroll_x = line_edit->focused && !showing_placeholder
                        ? std::max(0.0f, cursor_pixel - content.size.x + 4) : 0.0f;
                    const float text_y = position.y + std::max(0.0f,
                        (child_size.y - (text ? text->height : measured_height)) * 0.5f);
                    if (line_edit->focused && !showing_placeholder && line_edit->selection_active) {
                        const auto selection_start = std::min(line_edit->cursor_position,
                                                              line_edit->selection_anchor);
                        const auto selection_end = std::max(line_edit->cursor_position,
                                                            line_edit->selection_anchor);
                        const auto start_byte = ui_detail::utf8_byte_offset(line_edit->text, selection_start);
                        const auto end_byte = ui_detail::utf8_byte_offset(line_edit->text, selection_end);
                        int selection_x = 0, selection_height = 0, selection_width = 0;
                        if (!ui_detail::measure_text(line_edit->text.substr(0, start_byte),
                                                     selection_x, selection_height, error, font_size_) ||
                            !ui_detail::measure_text(line_edit->text.substr(start_byte,
                                    end_byte - start_byte), selection_width, selection_height,
                                    error, font_size_)) {
                            ok = false; return;
                        }
                        if (selection_width > 0) {
                            Color selection = theme ? theme->focus : Color{0.55f, 0.085f, 0.12f, 1};
                            selection.a *= 0.65f;
                            if (!draw_part(26,
                                    {{content.position.x + selection_x - scroll_x, text_y},
                                     {static_cast<float>(selection_width),
                                      static_cast<float>(std::max(1, text ? text->height : selection_height))}},
                                    selection, nullptr, &content)) { ok = false; return; }
                        }
                    }
                    if (text && text->width > 0 && text->height > 0) {
                        Color text_color = theme ? theme->text : Color{0.94f, 0.92f, 0.90f, 1};
                        if (showing_placeholder) text_color.a *= 0.58f;
                        if (!draw_part(27,
                                {{content.position.x - scroll_x, text_y},
                                 {static_cast<float>(text->width), static_cast<float>(text->height)}},
                                text_color, text, &content)) { ok = false; return; }
                    }
                    if (line_edit->focused) {
                        const float caret_y = text ? text_y : position.y +
                            std::max(0.0f, (child_size.y - font_size_) * 0.5f);
                        const float caret_height = static_cast<float>(std::max(1, text ? text->height : font_size_));
                        const float caret_x = showing_placeholder ? content.position.x
                            : content.position.x + cursor_pixel - scroll_x;
                        if (!draw_part(28, {{caret_x, caret_y}, {1, caret_height}},
                                theme ? theme->text : Color{0.94f, 0.92f, 0.90f, 1},
                                nullptr, &content)) { ok = false; return; }
                    }
                } else if (const auto* tabs = node_cast<TabContainer>(&node); tabs && !tabs->children().empty()) {
                    const auto count = std::min<std::size_t>(tabs->children().size(), 252);
                    const float header = std::max(0.0f, std::min(tabs->tab_bar_height, child_size.y));
                    for (std::size_t index = 0; index < count; ++index) {
                        const auto page_count = tabs->children().size();
                        const float left = position.x + child_size.x * static_cast<float>(index) / page_count;
                        const float right = position.x + child_size.x * static_cast<float>(index + 1) / page_count;
                        Color active_tab = theme ? theme->focus : Color{0.72f,0.18f,0.20f,1};
                        if (tabs->focused) {
                            active_tab.r = std::min(1.0f, active_tab.r + 0.20f);
                            active_tab.g = std::min(1.0f, active_tab.g + 0.20f);
                            active_tab.b = std::min(1.0f, active_tab.b + 0.20f);
                        }
                        const Color color = index == tabs->current_tab
                            ? active_tab
                            : (theme ? theme->panel_background : Color{0.12f, 0.12f, 0.14f, 1});
                        const auto part = static_cast<std::uint8_t>(4 + index);
                        seen_meshes.insert(MeshKey{&node, part, display});
                        if (!draw_quad(&node, part, Rect2{{left, position.y}, {right - left, header}},
                                       color, nullptr, nullptr, width, height, display, error)) {
                            ok = false; return;
                        }
                        if (font_size_ > 0 && index < tabs->children().size()) {
                            const auto* page = tabs->children()[index].get();
                            if (page && !page->name.empty()) {
                                auto* text = load_text(&node, page->name, display, error, 1);
                                if (!text) { ok = false; return; }
                                seen_textures.insert(MeshKey{&node, 1, display});
                                const float pad = 5.0f;
                                const float scale = text->height > 0
                                    ? std::min((header - pad * 2) / text->height,
                                        (right - left - pad * 2) / std::max(1, text->width)) : 0.0f;
                                const Vector2 size{text->width * scale, text->height * scale};
                                if (size.x > 0 && size.y > 0 && !draw_quad(&node, 11,
                                        {{left + ((right - left) - size.x) * .5f,
                                          position.y + (header - size.y) * .5f}, size},
                                        theme ? theme->text : Color{1,1,1,1}, text, nullptr,
                                        width, height, display, error)) {
                                    ok = false; return;
                                }
                            }
                        }
                    }
                } else if (const auto* list = node_cast<ItemList>(&node)) {
                    if (list->row_height <= 0 || !std::isfinite(list->row_height)) {
                        error = "GX2 ItemList row_height must be positive"; ok = false; return;
                    }
                    Rect2 item_clip{position, child_size};
                    if (!clip_stack_.empty() && !intersect_rect(item_clip, clip_stack_.back(), item_clip))
                        item_clip = {{0, 0}, {0, 0}};
                    const std::size_t first = static_cast<std::size_t>(std::max<float>(0,
                        std::floor((item_clip.position.y - position.y) / list->row_height)));
                    const std::size_t last = std::min(list->items.size(), static_cast<std::size_t>(
                        std::max<float>(0, std::ceil((item_clip.position.y + item_clip.size.y - position.y) /
                            list->row_height))));
                    if (last - std::min(first, last) > 116) {
                        error = "GX2 ItemList viewport exceeds 116 visible rows"; ok = false; return;
                    }
                    for (std::size_t index = first; index < last; ++index) {
                        const auto row_slot = index - first;
                        const float top = position.y + static_cast<float>(index) * list->row_height;
                        const Rect2 row{{position.x, top}, {child_size.x, list->row_height}};
                        const Color fill = static_cast<int>(index) == list->selected
                            ? (theme ? theme->focus : Color{0.55f,0.085f,0.12f,1})
                            : (theme ? theme->button_normal : Color{0.17f,0.175f,0.185f,1});
                        const auto row_part = static_cast<uint8_t>(row_slot);
                        seen_meshes.insert(MeshKey{&node, row_part, display});
                        if (!draw_quad(&node, row_part, row, fill, nullptr, &item_clip,
                                       width, height, display, error)) { ok = false; return; }
                        if (!list->items[index].empty()) {
                            const auto slot = static_cast<uint8_t>(16 + row_slot);
                            auto* texture = load_text(&node, list->items[index], display, error, slot);
                            if (!texture) { ok = false; return; }
                            seen_textures.insert(MeshKey{&node, slot, display});
                            const float text_height = std::min(list->row_height - 4, static_cast<float>(texture->height));
                            if (text_height > 0 && texture->height > 0) {
                                const float scale = text_height / static_cast<float>(texture->height);
                                const Rect2 text_rect{{position.x + 8, top + (list->row_height - text_height) * .5f},
                                    {texture->width * scale, text_height}};
                                const auto text_part = static_cast<uint8_t>(128 + row_slot);
                                seen_meshes.insert(MeshKey{&node, text_part, display});
                                if (!draw_quad(&node, text_part, text_rect,
                                        theme ? theme->text : Color{1,1,1,1}, texture, &item_clip,
                                        width, height, display, error)) { ok = false; return; }
                            }
                        }
                    }
                    if (list->focused) {
                        const Color focus = theme ? theme->focus : Color{0.55f,0.085f,0.12f,1};
                        const Rect2 edges[] = {{position,{child_size.x,2}},
                            {{position.x,position.y+child_size.y-2},{child_size.x,2}},
                            {position,{2,child_size.y}},
                            {{position.x+child_size.x-2,position.y},{2,child_size.y}}};
                        for (uint8_t edge = 0; edge < 4; ++edge) {
                            const auto part = static_cast<uint8_t>(244 + edge);
                            seen_meshes.insert(MeshKey{&node, part, display});
                            if (!draw_quad(&node, part, edges[edge], focus, nullptr, &item_clip,
                                    width, height, display, error)) { ok = false; return; }
                        }
                    }
                } else if (const auto* check_box = node_cast<CheckBox>(&node)) {
                    const float side = std::min(22.0f, child_size.y);
                    const Rect2 square{{position.x, position.y + (child_size.y - side) * 0.5f}, {side, side}};
                    seen_meshes.insert(MeshKey{&node, 0, display});
                    if (!draw_quad(&node, 0, square,
                                   theme ? theme->button_normal : Color{0.12f, 0.13f, 0.15f, 1}, nullptr,
                                   nullptr, width, height, display, error)) { ok = false; return; }
                    if (check_box->checked && side > 8.0f) {
                        const Rect2 mark{{square.position.x + 5, square.position.y + 5},
                                         {side - 10, side - 10}};
                        seen_meshes.insert(MeshKey{&node, 1, display});
                        if (!draw_quad(&node, 1, mark,
                                       theme ? theme->focus : Color{0.92f, 0.28f, 0.22f, 1}, nullptr,
                                       nullptr, width, height, display, error)) { ok = false; return; }
                    }
                    if (!check_box->text.empty()) {
                        auto* texture = load_text(&node, check_box->text, display, error);
                        if (!texture) { ok = false; return; }
                        seen_textures.insert(MeshKey{&node, 2, display});
                        const float text_height = std::min(static_cast<float>(texture->height), child_size.y);
                        const float scale = text_height / static_cast<float>(texture->height);
                        const Rect2 text_rect{{position.x + side + 8,
                            position.y + (child_size.y - text_height) * 0.5f},
                            {static_cast<float>(texture->width) * scale, text_height}};
                        seen_meshes.insert(MeshKey{&node, 3, display});
                        if (!draw_quad(&node, 3, text_rect,
                                       theme ? theme->text : Color{1, 1, 1, 1}, texture,
                                       nullptr, width, height, display, error)) ok = false;
                    }
                } else if (const auto* button = node_cast<Button>(&node)) {
                    const Color color = button->focused && theme ? theme->focus :
                        (button->hovered || button->focused)
                            ? (theme ? theme->button_hover : button->hover_color)
                            : (theme ? theme->button_normal : button->normal_color);
                    seen_meshes.insert(MeshKey{&node, 0, display});
                    if (!draw_quad(&node, 0, Rect2{position, child_size}, color, nullptr,
                                   nullptr, width, height, display, error)) { ok = false; return; }
                    if (!button->text.empty()) {
                        auto* texture = load_text(&node, button->text, display, error);
                        if (!texture) { ok = false; return; }
                        seen_textures.insert(MeshKey{&node, 2, display});
                        const float padding = std::max(0.0f, theme ? theme->button_padding : 12.0f);
                        const Rect2 content{{position.x + padding, position.y + padding},
                            {std::max(0.0f, child_size.x - padding * 2.0f),
                             std::max(0.0f, child_size.y - padding * 2.0f)}};
                        if (texture->width > 0 && texture->height > 0 &&
                            content.size.x > 0 && content.size.y > 0) {
                            const float scale = std::min(content.size.x / static_cast<float>(texture->width),
                                                         content.size.y / static_cast<float>(texture->height));
                            const Vector2 text_size{texture->width * scale, texture->height * scale};
                            const Rect2 text_rect{{content.position.x + (content.size.x - text_size.x) * 0.5f,
                                                   content.position.y + (content.size.y - text_size.y) * 0.5f}, text_size};
                            seen_meshes.insert(MeshKey{&node, 1, display});
                            if (!draw_quad(&node, 1, text_rect,
                                           theme ? theme->text : Color{1, 1, 1, 1}, texture,
                                           &content, width, height, display, error)) ok = false;
                        }
                    }
                } else if (const auto* label = node_cast<Label>(&node)) {
                    if (!label->text.empty()) {
                        auto* texture = load_text(&node, label->text, display, error);
                        if (!texture) { ok = false; return; }
                        seen_textures.insert(MeshKey{&node, 2, display});
                        float draw_width = rectangle.size.x > 0 ? rectangle.size.x : static_cast<float>(texture->width);
                        float draw_height = rectangle.size.y > 0 ? rectangle.size.y : static_cast<float>(texture->height);
                        const float scale = std::min(draw_width / texture->width, draw_height / texture->height);
                        draw_width = texture->width * scale;
                        draw_height = texture->height * scale;
                        const Rect2 text_rect{position, {draw_width, draw_height}};
                        seen_meshes.insert(MeshKey{&node, 1, display});
                        if (!draw_quad(&node, 1, text_rect,
                                       theme ? theme->text : Color{1, 1, 1, 1}, texture,
                                       nullptr, width, height, display, error)) ok = false;
                    }
                }
            }
        } else add_node_offset(node, position);

        Vector2 child_parent_position = position;
        Vector2 child_parent_size = child_size;
        const auto* scroll = node_cast<ScrollBox>(&node);
        if (scroll) {
            Rect2 scroll_clip{position, child_size};
            if (!clip_stack_.empty()) {
                Rect2 intersection{};
                if (!intersect_rect(scroll_clip, clip_stack_.back(), intersection))
                    scroll_clip = {{0, 0}, {0, 0}};
                else scroll_clip = intersection;
            }
            clip_stack_.push_back(scroll_clip);
            child_parent_position = position - scroll->scroll_offset;
            child_parent_size = scroll->content_size();
        }
        for (std::size_t index = 0; index < node.children().size(); ++index)
            if (scene_child_is_active(node, index))
                self(self, *node.children()[index], child_parent_position, child_parent_size, in_gamepad, false);
        if (scroll) {
            clip_stack_.pop_back();
            if (scroll->show_scrollbar) {
                const auto content = scroll->content_size();
                const auto maximum = scroll->max_scroll_offset();
                const Rect2 viewport_clip{position, child_size};
                const Color track = theme ? theme->panel_border : Color{0.28f, 0.29f, 0.31f, 1};
                const Color thumb = theme ? theme->focus
                    : Color{0.55f, 0.085f, 0.12f, 1};
                if (maximum.y > 0 && content.y > child_size.y && child_size.y > 0) {
                    const real_t thumb_height = std::min(child_size.y,
                        std::max<real_t>(18, child_size.y * child_size.y / content.y));
                    const real_t travel = std::max<real_t>(0, child_size.y - thumb_height);
                    const real_t thumb_y = position.y + travel * scroll->scroll_offset.y / maximum.y;
                    if (!draw_quad(&node, 240, {{position.x + child_size.x - 6, position.y}, {6, child_size.y}},
                                   track, nullptr, &viewport_clip, width, height, display, error) ||
                        !draw_quad(&node, 241, {{position.x + child_size.x - 6, thumb_y}, {6, thumb_height}},
                                   thumb, nullptr, &viewport_clip, width, height, display, error)) {
                        ok = false; return;
                    }
                    seen_meshes.insert(MeshKey{&node, 240, display});
                    seen_meshes.insert(MeshKey{&node, 241, display});
                }
                if (maximum.x > 0 && content.x > child_size.x && child_size.x > 0) {
                    const real_t thumb_width = std::min(child_size.x,
                        std::max<real_t>(18, child_size.x * child_size.x / content.x));
                    const real_t travel = std::max<real_t>(0, child_size.x - thumb_width);
                    const real_t thumb_x = position.x + travel * scroll->scroll_offset.x / maximum.x;
                    if (!draw_quad(&node, 242, {{position.x, position.y + child_size.y - 6}, {child_size.x, 6}},
                                   track, nullptr, &viewport_clip, width, height, display, error) ||
                        !draw_quad(&node, 243, {{thumb_x, position.y + child_size.y - 6}, {thumb_width, 6}},
                                   thumb, nullptr, &viewport_clip, width, height, display, error)) {
                        ok = false; return;
                    }
                    seen_meshes.insert(MeshKey{&node, 242, display});
                    seen_meshes.insert(MeshKey{&node, 243, display});
                }
            }
        }
    };

    const Vector2 viewport{static_cast<real_t>(width), static_cast<real_t>(height)};
    visit(visit, root, {}, viewport, false, true);
    clip_stack_.clear();
    if (ok) {
        const auto state = display_state(width, height, 0, 0, width, height);
        const auto reset = proteus_gfx_gx2_set_render_state(&state);
        if (reset != PROTEUS_GFX_GX2_OK) {
            error = gx2_error(reset);
            ok = false;
        }
    }
    if (ok) {
        prune(seen_meshes, seen_textures, display);
        error.clear();
    }
    return ok;
}

void Gx2UiRenderer::prune(const std::unordered_set<MeshKey, MeshKeyHash>& seen_meshes,
                          const std::unordered_set<MeshKey, MeshKeyHash>& seen_textures,
                          SceneDisplayTarget display) {
    for (auto iterator = meshes_.begin(); iterator != meshes_.end();) {
        if (iterator->first.display == display && seen_meshes.find(iterator->first) == seen_meshes.end()) {
            proteus_gfx_gx2_mesh_destroy(iterator->second.mesh);
            iterator = meshes_.erase(iterator);
        } else ++iterator;
    }
    for (auto iterator = textures_.begin(); iterator != textures_.end();) {
        if (iterator->first.display == display && seen_textures.find(iterator->first) == seen_textures.end()) {
            proteus_gfx_gx2_texture_destroy(iterator->second.texture);
            iterator = textures_.erase(iterator);
        } else ++iterator;
    }
}

void Gx2UiRenderer::clear() {
    for (auto& item : meshes_) proteus_gfx_gx2_mesh_destroy(item.second.mesh);
    meshes_.clear();
    for (auto& item : textures_) proteus_gfx_gx2_texture_destroy(item.second.texture);
    textures_.clear();
}

} // namespace proteus
