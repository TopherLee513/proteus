#include <proteus/ui_gx.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <utility>
#include <proteus/image.h>
#include <proteus/ttf.h>

#include "text_metrics.hpp"

#ifndef PROTEUS_GX_UI_HAS_IMAGE
#define PROTEUS_GX_UI_HAS_IMAGE 0
#endif
#ifndef PROTEUS_GX_UI_HAS_TTF
#define PROTEUS_GX_UI_HAS_TTF 0
#endif

namespace proteus {
namespace {

uint8_t channel(real_t value) {
    return static_cast<uint8_t>(std::max(0.0f, std::min(1.0f, value)) * 255.0f + 0.5f);
}

const Theme* inherited_theme(const Node& node) {
    for (const Node* owner = &node; owner; owner = owner->parent())
        if (const auto* control = node_cast<NodeUI>(owner); control && control->theme)
            return control->theme.get();
    return nullptr;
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

ProteusGfxGxResult draw_solid(uint32_t width, uint32_t height,
                              const Rect2& rectangle, const Color& color) {
    if (rectangle.size.x <= 0 || rectangle.size.y <= 0) return PROTEUS_GFX_GX_OK;
    ProteusGfxVertex2D vertices[4]{};
    const uint8_t rgba[4]{channel(color.r), channel(color.g), channel(color.b), channel(color.a)};
    const float left = rectangle.position.x;
    const float top = rectangle.position.y;
    const float right = left + rectangle.size.x;
    const float bottom = top + rectangle.size.y;
    const float positions[4][2]{{left, top}, {right, top}, {right, bottom}, {left, bottom}};
    for (std::size_t index = 0; index < 4; ++index) {
        vertices[index].x = positions[index][0];
        vertices[index].y = positions[index][1];
        std::copy(rgba, rgba + 4, vertices[index].rgba);
    }
    constexpr uint32_t indices[6]{0, 1, 2, 0, 2, 3};
    return proteus_gfx_gx_draw_triangles_2d(width, height, vertices, 4, indices, 6);
}

const char* gx_error(ProteusGfxGxResult result) {
    switch (result) {
        case PROTEUS_GFX_GX_OK: return "success";
        case PROTEUS_GFX_GX_INVALID_ARGUMENT: return "invalid GX UI geometry";
        case PROTEUS_GFX_GX_RESOURCE_ERROR: return "GX UI geometry submission failed";
    }
    return "unknown GX UI error";
}

} // namespace

GxUiRenderer::GxUiRenderer(uint32_t framebuffer_width, uint32_t framebuffer_height)
    : width_(framebuffer_width), height_(framebuffer_height) {}

GxUiRenderer::~GxUiRenderer() {
    clear();
#if PROTEUS_GX_UI_HAS_TTF
    if (font_size_ > 0) proteus_ttf_close();
#endif
}

std::size_t GxUiRenderer::KeyHash::operator()(const Key& key) const noexcept {
    const auto address = reinterpret_cast<uintptr_t>(key.node);
    return static_cast<std::size_t>((address >> 4u) ^ (address << 7u) ^ key.part);
}

bool GxUiRenderer::set_font(const std::string& path, int point_size, std::string& error) {
#if PROTEUS_GX_UI_HAS_TTF
    if (path.empty() || point_size <= 0) {
        error = "GX UI font path and point size must be valid";
        return false;
    }
    for (auto it = textures_.begin(); it != textures_.end();) {
        if (it->second.text) {
            proteus_gfx_gx_texture_destroy(it->second.texture);
            it = textures_.erase(it);
        } else ++it;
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
    error = "SDL2_ttf is unavailable for the GX UI target";
    return false;
#endif
}

GxUiRenderer::TextureEntry* GxUiRenderer::load_texture(
    const Node* node, const std::string& path, std::string& error) {
#if PROTEUS_GX_UI_HAS_IMAGE
    const Key key{node, 0};
    auto found = textures_.find(key);
    if (found != textures_.end() && !found->second.text && found->second.source == path)
        return &found->second;
    if (found != textures_.end()) {
        proteus_gfx_gx_texture_destroy(found->second.texture);
        textures_.erase(found);
    }
    ProteusImage image{};
    if (proteus_image_load(path.c_str(), &image) != 0) {
        error = proteus_image_error();
        return nullptr;
    }
    TextureEntry entry;
    entry.source = path;
    entry.width = image.width;
    entry.height = image.height;
    const auto result = proteus_gfx_gx_texture_create_rgba8(
        image.rgba, static_cast<uint32_t>(image.width), static_cast<uint32_t>(image.height),
        static_cast<uint32_t>(image.width) * 4u, PROTEUS_GFX_GX_FILTER_LINEAR,
        &entry.texture);
    proteus_image_free(&image);
    if (result != PROTEUS_GFX_GX_OK) {
        error = gx_error(result);
        return nullptr;
    }
    return &textures_.emplace(key, std::move(entry)).first->second;
#else
    (void)node;
    (void)path;
    error = "image decoding is unavailable for the GX UI target";
    return nullptr;
#endif
}

GxUiRenderer::TextureEntry* GxUiRenderer::load_text(
    const Node* node, const std::string& text, bool wrap, uint32_t wrap_width,
    std::string& error, uint8_t cache_slot) {
#if PROTEUS_GX_UI_HAS_TTF
    if (font_size_ <= 0) {
        error = "GX UI text requires set_font() before drawing labels or button captions";
        return nullptr;
    }
    const std::string source = font_path_ + "#" + std::to_string(font_size_) + ":" +
        (wrap ? "wrap:" + std::to_string(wrap_width) + ":" : "plain:") + text;
    const Key key{node, cache_slot};
    auto found = textures_.find(key);
    if (found != textures_.end() && found->second.text && found->second.source == source)
        return &found->second;
    if (found != textures_.end()) {
        proteus_gfx_gx_texture_destroy(found->second.texture);
        textures_.erase(found);
    }
    ProteusImage image{};
    const int rendered = wrap
        ? proteus_ttf_render_wrapped(text.c_str(), wrap_width, &image)
        : proteus_ttf_render(text.c_str(), &image);
    if (rendered != 0) {
        error = proteus_ttf_error();
        return nullptr;
    }
    TextureEntry entry;
    entry.source = source;
    entry.width = image.width;
    entry.height = image.height;
    entry.text = true;
    const auto result = proteus_gfx_gx_texture_create_rgba8(
        image.rgba, static_cast<uint32_t>(image.width), static_cast<uint32_t>(image.height),
        static_cast<uint32_t>(image.width) * 4u, PROTEUS_GFX_GX_FILTER_LINEAR,
        &entry.texture);
    proteus_image_free(&image);
    if (result != PROTEUS_GFX_GX_OK) {
        error = gx_error(result);
        return nullptr;
    }
    return &textures_.emplace(key, std::move(entry)).first->second;
#else
    (void)node;
    (void)text;
    (void)wrap;
    (void)wrap_width;
    (void)cache_slot;
    error = "SDL2_ttf is unavailable for the GX UI target";
    return nullptr;
#endif
}

bool GxUiRenderer::draw_quad(const Node* node, uint8_t part, const Rect2& rectangle,
                             const Color& color, const TextureEntry* texture,
                             const Rect2* clip, std::string& error) {
    (void)node;
    (void)part;
    if (rectangle.size.x <= 0 || rectangle.size.y <= 0 ||
        !std::isfinite(rectangle.position.x) || !std::isfinite(rectangle.position.y) ||
        !std::isfinite(rectangle.size.x) || !std::isfinite(rectangle.size.y)) return true;
    Rect2 effective{{0, 0}, {static_cast<real_t>(width_), static_cast<real_t>(height_)}};
    if (clip && !intersect_rect(effective, *clip, effective)) return true;
    if (!clip_stack_.empty() && !intersect_rect(effective, clip_stack_.back(), effective)) return true;
    const int32_t left = static_cast<int32_t>(std::floor(effective.position.x));
    const int32_t top = static_cast<int32_t>(std::floor(effective.position.y));
    const int32_t right = static_cast<int32_t>(std::ceil(effective.position.x + effective.size.x));
    const int32_t bottom = static_cast<int32_t>(std::ceil(effective.position.y + effective.size.y));
    const auto scissor = proteus_gfx_gx_set_scissor(width_, height_, left, top,
        static_cast<uint32_t>(std::max(0, right - left)),
        static_cast<uint32_t>(std::max(0, bottom - top)));
    if (scissor != PROTEUS_GFX_GX_OK) {
        error = gx_error(scissor);
        return false;
    }
    ProteusGfxGxResult result = PROTEUS_GFX_GX_OK;
    if (!texture) {
        result = draw_solid(width_, height_, rectangle, color);
    } else {
        ProteusGfxVertex2D vertices[4]{};
        const uint8_t rgba[4]{channel(color.r), channel(color.g), channel(color.b), channel(color.a)};
        const float left_x = rectangle.position.x;
        const float top_y = rectangle.position.y;
        const float right_x = left_x + rectangle.size.x;
        const float bottom_y = top_y + rectangle.size.y;
        const float positions[4][2]{{left_x, top_y}, {right_x, top_y},
                                    {right_x, bottom_y}, {left_x, bottom_y}};
        const float uvs[4][2]{{0, 0}, {1, 0}, {1, 1}, {0, 1}};
        for (std::size_t index = 0; index < 4; ++index) {
            vertices[index].x = positions[index][0];
            vertices[index].y = positions[index][1];
            vertices[index].u = uvs[index][0];
            vertices[index].v = uvs[index][1];
            std::copy(rgba, rgba + 4, vertices[index].rgba);
        }
        constexpr uint32_t indices[6]{0, 1, 2, 0, 2, 3};
        result = proteus_gfx_gx_draw_triangles_2d_textured(
            width_, height_, vertices, 4, indices, 6, texture->texture);
    }
    if (result != PROTEUS_GFX_GX_OK) {
        error = gx_error(result);
        return false;
    }
    return true;
}

void GxUiRenderer::prune(const std::unordered_set<Key, KeyHash>& seen) {
    for (auto it = textures_.begin(); it != textures_.end();) {
        if (seen.find(it->first) == seen.end()) {
            proteus_gfx_gx_texture_destroy(it->second.texture);
            it = textures_.erase(it);
        } else ++it;
    }
}

void GxUiRenderer::clear() {
    for (auto& entry : textures_)
        if (entry.second.texture) proteus_gfx_gx_texture_destroy(entry.second.texture);
    textures_.clear();
    clip_stack_.clear();
}

bool GxUiRenderer::draw(const Node& root, std::string& error) {
    if (!width_ || width_ > 2047 || !height_ || height_ > 2047) {
        error = "GX NodeUI requires framebuffer dimensions from 1 to 2047";
        return false;
    }

    std::unordered_set<Key, KeyHash> seen;
    clip_stack_.clear();
    bool ok = true;
    auto visit = [&](auto&& self, const Node& node, Vector2 parent_position,
                     Vector2 parent_size, bool is_root) -> void {
        if (!ok || !node.visible) return;
        const Theme* theme = inherited_theme(node);
        Vector2 position = parent_position;
        Vector2 child_size = parent_size;
        if (const auto* ui = node_cast<NodeUI>(&node)) {
            const Rect2 rectangle = resolve_control_rect(*ui, parent_position, parent_size);
            position = rectangle.position;
            child_size = rectangle.size;
            if (is_root && child_size.x <= 0 && child_size.y <= 0) child_size = parent_size;

            const bool positive_rect = child_size.x > 0 && child_size.y > 0;
            if (ui->enabled && positive_rect) {
                if (const auto* color_rect = node_cast<ColorRect>(&node)) {
                    seen.insert(Key{&node, 0});
                    if (!draw_quad(&node, 0, {position, child_size}, color_rect->color,
                                   nullptr, nullptr, error)) { ok = false; return; }
                } else if (const auto* panel = node_cast<Panel>(&node)) {
                    const Color fill = theme ? theme->panel_background : panel->background_color;
                    const Color border = theme ? theme->panel_border : panel->border_color;
                    const real_t border_width = std::max(0.0f,
                        theme ? theme->border_width : panel->border_width);
                    if (!draw_quad(&node, 0, {position, child_size}, fill, nullptr, nullptr, error)) {
                        ok = false;
                        return;
                    }
                    const real_t x = std::min(border_width, child_size.x * 0.5f);
                    const real_t y = std::min(border_width, child_size.y * 0.5f);
                    const Rect2 edges[] = {
                        {position, {child_size.x, y}},
                        {{position.x, position.y + child_size.y - y}, {child_size.x, y}},
                        {position, {x, child_size.y}},
                        {{position.x + child_size.x - x, position.y}, {x, child_size.y}}
                    };
                    for (const auto& edge : edges)
                        if (border_width > 0 && !draw_quad(&node, 1, edge, border, nullptr, nullptr, error)) {
                            ok = false;
                            return;
                        }
                } else if (const auto* image_node = node_cast<TextureRect>(&node)) {
                    if (!image_node->texture_path.empty()) {
                        auto* texture = load_texture(&node, image_node->texture_path, error);
                        if (!texture) { ok = false; return; }
                        seen.insert(Key{&node, 0});
                        real_t draw_width = child_size.x;
                        real_t draw_height = child_size.y;
                        const auto mode = image_node->aspect_mode;
                        if (mode != TextureRect::AspectMode::Ignore && texture->width > 0 && texture->height > 0) {
                            const real_t sx = child_size.x / static_cast<real_t>(texture->width);
                            const real_t sy = child_size.y / static_cast<real_t>(texture->height);
                            const real_t scale = mode == TextureRect::AspectMode::Cover
                                ? std::max(sx, sy) : std::min(sx, sy);
                            draw_width = texture->width * scale;
                            draw_height = texture->height * scale;
                        }
                        real_t x = position.x;
                        real_t y = position.y;
                        if (mode == TextureRect::AspectMode::KeepCentered ||
                            mode == TextureRect::AspectMode::Cover) {
                            x += (child_size.x - draw_width) * 0.5f;
                            y += (child_size.y - draw_height) * 0.5f;
                        }
                        const Rect2 image_rect{{x, y}, {draw_width, draw_height}};
                        const Rect2* clip = mode == TextureRect::AspectMode::Cover
                            ? &rectangle : nullptr;
                        if (!draw_quad(&node, 2, image_rect, Color{1,1,1,1}, texture, clip, error)) {
                            ok = false;
                            return;
                        }
                    }
                } else if (const auto* line_edit = node_cast<LineEdit>(&node)) {
                    const Color fill = theme ? theme->button_normal : Color{0.12f, 0.10f, 0.11f, 1};
                    const Color border = line_edit->focused && theme ? theme->focus
                        : (theme ? theme->panel_border : Color{0.42f, 0.16f, 0.18f, 1});
                    if (!draw_quad(&node, 20, {position, child_size}, fill, nullptr, nullptr, error)) {
                        ok = false; return;
                    }
                    const real_t edge = line_edit->focused ? 2.0f
                        : std::max<real_t>(1.0f, theme ? theme->border_width : 1.0f);
                    const Rect2 edges[] = {
                        {position, {child_size.x, edge}},
                        {{position.x, position.y + child_size.y - edge}, {child_size.x, edge}},
                        {position, {edge, child_size.y}},
                        {{position.x + child_size.x - edge, position.y}, {edge, child_size.y}}
                    };
                    for (uint8_t index = 0; index < 4; ++index) {
                        if (!draw_quad(&node, static_cast<uint8_t>(21 + index), edges[index], border,
                                       nullptr, nullptr, error)) { ok = false; return; }
                    }
                    const Rect2 content{{position.x + 7, position.y + 2},
                        {std::max<real_t>(0, child_size.x - 14), std::max<real_t>(0, child_size.y - 4)}};
                    const bool showing_placeholder = line_edit->text.empty();
                    const std::string& visible_text = showing_placeholder
                        ? line_edit->placeholder : line_edit->text;
                    TextureEntry* text = nullptr;
                    if (!visible_text.empty()) {
                        text = load_text(&node, visible_text, false, 0, error, 250);
                        if (!text) { ok = false; return; }
                        seen.insert(Key{&node, 250});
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
                    const real_t scroll_x = line_edit->focused && !showing_placeholder
                        ? std::max<real_t>(0, cursor_pixel - content.size.x + 4) : 0;
                    const real_t text_y = position.y + std::max<real_t>(0,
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
                            if (!draw_quad(&node, 26,
                                    {{content.position.x + selection_x - scroll_x, text_y},
                                     {static_cast<real_t>(selection_width),
                                      static_cast<real_t>(std::max(1, text ? text->height : selection_height))}},
                                    selection, nullptr, &content, error)) { ok = false; return; }
                        }
                    }
                    if (text && text->width > 0 && text->height > 0) {
                        Color text_color = theme ? theme->text : Color{0.94f, 0.92f, 0.90f, 1};
                        if (showing_placeholder) text_color.a *= 0.58f;
                        if (!draw_quad(&node, 27,
                                {{content.position.x - scroll_x, text_y},
                                 {static_cast<real_t>(text->width), static_cast<real_t>(text->height)}},
                                text_color, text, &content, error)) { ok = false; return; }
                    }
                    if (line_edit->focused) {
                        const real_t caret_y = text ? text_y : position.y +
                            std::max<real_t>(0, (child_size.y - font_size_) * 0.5f);
                        const real_t caret_height = std::max<real_t>(1, text ? text->height : font_size_);
                        const real_t caret_x = showing_placeholder ? content.position.x
                            : content.position.x + cursor_pixel - scroll_x;
                        if (!draw_quad(&node, 28, {{caret_x, caret_y}, {1, caret_height}},
                                theme ? theme->text : Color{0.94f, 0.92f, 0.90f, 1},
                                nullptr, &content, error)) { ok = false; return; }
                    }
                } else if (const auto* check = node_cast<CheckBox>(&node)) {
                    const real_t side = std::min(20.0f, child_size.y);
                    const Rect2 square{{position.x, position.y + (child_size.y - side) * 0.5f}, {side, side}};
                    if (!draw_quad(&node, 3, square,
                            theme ? theme->button_normal : check->normal_color, nullptr, nullptr, error)) {
                        ok = false;
                        return;
                    }
                    const Color outline = check->focused && theme ? theme->focus
                        : (theme ? theme->panel_border : Color{0.28f,0.29f,0.31f,1});
                    const real_t edge = check->focused ? 2.0f : 1.0f;
                    const Rect2 edges[] = {
                        {square.position, {side, edge}},
                        {{square.position.x, square.position.y + side - edge}, {side, edge}},
                        {square.position, {edge, side}},
                        {{square.position.x + side - edge, square.position.y}, {edge, side}}
                    };
                    for (const auto& border : edges)
                        if (!draw_quad(&node, 4, border, outline, nullptr, nullptr, error)) {
                            ok = false;
                            return;
                        }
                    if (check->checked && side > 8.0f) {
                        const Rect2 mark{{square.position.x + 5, square.position.y + 5},
                                         {side - 10, side - 10}};
                        if (!draw_quad(&node, 5, mark, theme ? theme->focus : Color{0.72f,0.12f,0.16f,1},
                                       nullptr, nullptr, error)) { ok = false; return; }
                    }
                    if (!check->text.empty()) {
                        auto* text = load_text(&node, check->text, false, 0, error);
                        if (!text) { ok = false; return; }
                        seen.insert(Key{&node, 1});
                        const real_t text_height = std::min(static_cast<real_t>(text->height), child_size.y);
                        const real_t scale = text->height > 0 ? text_height / text->height : 1.0f;
                        const Rect2 text_rect{{position.x + side + 8,
                            position.y + (child_size.y - text_height) * 0.5f},
                            {text->width * scale, text_height}};
                        if (!draw_quad(&node, 6, text_rect, theme ? theme->text : Color{1,1,1,1},
                                       text, nullptr, error)) { ok = false; return; }
                    }
                } else if (const auto* list = node_cast<ItemList>(&node)) {
                    if (list->row_height <= 0 || !std::isfinite(list->row_height)) {
                        error = "GX ItemList row_height must be positive"; ok = false; return;
                    }
                    Rect2 item_clip{position, child_size};
                    if (!clip_stack_.empty() && !intersect_rect(item_clip, clip_stack_.back(), item_clip))
                        item_clip = {{0, 0}, {0, 0}};
                    const std::size_t first_row = static_cast<std::size_t>(std::max<real_t>(0,
                        std::floor((item_clip.position.y - position.y) / list->row_height)));
                    const std::size_t last_row = std::min(list->items.size(), static_cast<std::size_t>(
                        std::max<real_t>(0, std::ceil((item_clip.position.y + item_clip.size.y - position.y) /
                            list->row_height))));
                    if (last_row - std::min(first_row, last_row) > 116) {
                        error = "GX ItemList viewport exceeds 116 visible rows"; ok = false; return;
                    }
                    for (std::size_t index = first_row; index < last_row; ++index) {
                        const auto row_slot = index - first_row;
                        const real_t top = position.y + static_cast<real_t>(index) * list->row_height;
                        const Rect2 row{{position.x, top}, {child_size.x, list->row_height}};
                        const Color fill = static_cast<int>(index) == list->selected
                            ? (theme ? theme->focus : Color{0.55f,0.085f,0.12f,1})
                            : (theme ? theme->button_normal : Color{0.17f,0.175f,0.185f,1});
                        if (!draw_quad(&node, static_cast<uint8_t>(row_slot), row, fill,
                                       nullptr, &item_clip, error)) { ok = false; return; }
                        if (!list->items[index].empty()) {
                            auto* text = load_text(&node, list->items[index], false, 0, error,
                                static_cast<uint8_t>(16 + row_slot));
                            if (!text) { ok = false; return; }
                            seen.insert(Key{&node, static_cast<uint8_t>(16 + row_slot)});
                            const real_t height = std::min<real_t>(list->row_height - 4, text->height);
                            if (height > 0 && text->height > 0) {
                                const real_t scale = height / text->height;
                                const Rect2 text_rect{{position.x + 8, top + (list->row_height - height) * .5f},
                                    {text->width * scale, height}};
                                if (!draw_quad(&node, static_cast<uint8_t>(128 + row_slot), text_rect,
                                        theme ? theme->text : Color{1,1,1,1}, text, &item_clip, error)) {
                                    ok = false; return;
                                }
                            }
                        }
                    }
                    if (list->focused) {
                        const Color focus = theme ? theme->focus : Color{0.55f,0.085f,0.12f,1};
                        const Rect2 edges[] = {{position,{child_size.x,2}},
                            {{position.x,position.y+child_size.y-2},{child_size.x,2}},
                            {position,{2,child_size.y}},
                            {{position.x+child_size.x-2,position.y},{2,child_size.y}}};
                        for (uint8_t edge = 0; edge < 4; ++edge)
                            if (!draw_quad(&node, static_cast<uint8_t>(244 + edge), edges[edge],
                                    focus, nullptr, &item_clip, error)) { ok = false; return; }
                    }
                } else if (const auto* button = node_cast<Button>(&node)) {
                    const Color fill = button->hovered || button->focused
                        ? (theme ? theme->button_hover : button->hover_color)
                        : (theme ? theme->button_normal : button->normal_color);
                    if (!draw_quad(&node, 7, {position, child_size}, fill, nullptr, nullptr, error)) {
                        ok = false;
                        return;
                    }
                    const Color outline = button->focused
                        ? (theme ? theme->focus : Color{0.72f,0.12f,0.16f,1})
                        : (theme ? theme->panel_border : Color{0.28f,0.29f,0.31f,1});
                    const real_t edge = button->focused ? 2.0f
                        : std::max(1.0f, theme ? theme->border_width : 1.0f);
                    const Rect2 edges[] = {
                        {position, {child_size.x, edge}},
                        {{position.x, position.y + child_size.y - edge}, {child_size.x, edge}},
                        {position, {edge, child_size.y}},
                        {{position.x + child_size.x - edge, position.y}, {edge, child_size.y}}
                    };
                    for (const auto& border : edges)
                        if (!draw_quad(&node, 8, border, outline, nullptr, nullptr, error)) {
                            ok = false;
                            return;
                        }
                    if (!button->text.empty()) {
                        auto* text = load_text(&node, button->text, false, 0, error);
                        if (!text) { ok = false; return; }
                        seen.insert(Key{&node, 1});
                        const real_t padding = std::max(0.0f, theme ? theme->button_padding : 12.0f);
                        const Rect2 content{{position.x + padding, position.y + padding},
                            {std::max(0.0f, child_size.x - padding * 2),
                             std::max(0.0f, child_size.y - padding * 2)}};
                        if (text->width > 0 && text->height > 0 && content.size.x > 0 && content.size.y > 0) {
                            const real_t scale = std::min(content.size.x / text->width,
                                                         content.size.y / text->height);
                            const Vector2 text_size{text->width * scale, text->height * scale};
                            const Rect2 text_rect{{content.position.x + (content.size.x - text_size.x) * .5f,
                                                   content.position.y + (content.size.y - text_size.y) * .5f}, text_size};
                            if (!draw_quad(&node, 9, text_rect, theme ? theme->text : Color{1,1,1,1},
                                           text, &content, error)) { ok = false; return; }
                        }
                    }
                } else if (const auto* label = node_cast<Label>(&node)) {
                    if (!label->text.empty()) {
                        auto* text = load_text(&node, label->text, label->autowrap,
                            label->autowrap ? static_cast<uint32_t>(std::max(1.0f, child_size.x)) : 0, error);
                        if (!text) { ok = false; return; }
                        seen.insert(Key{&node, 1});
                        real_t draw_width = text->width;
                        real_t draw_height = text->height;
                        if (child_size.x > 0 && child_size.y > 0 && draw_width > 0 && draw_height > 0) {
                            const real_t scale = std::min(child_size.x / draw_width, child_size.y / draw_height);
                            draw_width *= scale;
                            draw_height *= scale;
                        }
                        if (!draw_quad(&node, 10, {position, {draw_width, draw_height}},
                                       theme ? theme->text : Color{1,1,1,1}, text, nullptr, error)) {
                            ok = false;
                            return;
                        }
                    }
                } else if (const auto* tabs = node_cast<TabContainer>(&node)) {
                    const real_t bar = std::max(0.0f, std::min(tabs->tab_bar_height, child_size.y));
                    const auto count = tabs->children().size();
                    if (count > 0) {
                        const real_t tab_width = child_size.x / static_cast<real_t>(count);
                        for (std::size_t i = 0; i < count; ++i) {
                            const Rect2 tab{{position.x + tab_width * i, position.y}, {tab_width, bar}};
                            Color active_tab = theme ? theme->focus : Color{0.72f,0.12f,0.16f,1};
                            if (tabs->focused) {
                                active_tab.r = std::min(1.0f, active_tab.r + 0.20f);
                                active_tab.g = std::min(1.0f, active_tab.g + 0.20f);
                                active_tab.b = std::min(1.0f, active_tab.b + 0.20f);
                            }
                            const Color fill = i == tabs->current_tab
                                ? active_tab
                                : (theme ? theme->button_normal : Color{0.17f,0.175f,0.185f,1});
                            if (!draw_quad(&node, static_cast<uint8_t>(i % 200), tab, fill,
                                           nullptr, nullptr, error)) { ok = false; return; }
                            if (font_size_ > 0 && i < 200) {
                                if (const auto* page = node.children()[i].get(); page && !page->name.empty()) {
                                    auto* text = load_text(&node, page->name, false, 0, error);
                                    if (!text) { ok = false; return; }
                                    seen.insert(Key{&node, 1});
                                    const real_t pad = 5.0f;
                                    const real_t scale = text->height > 0
                                        ? std::min((bar - pad * 2) / text->height,
                                                   (tab_width - pad * 2) / std::max(1, text->width)) : 1.0f;
                                    const Vector2 text_size{text->width * scale, text->height * scale};
                                    if (!draw_quad(&node, 11, {{tab.position.x + (tab.size.x - text_size.x) * .5f,
                                            tab.position.y + (tab.size.y - text_size.y) * .5f}, text_size},
                                            theme ? theme->text : Color{1,1,1,1}, text, nullptr, error)) {
                                        ok = false;
                                        return;
                                    }
                                }
                            }
                        }
                    }
                    child_size.y = std::max(0.0f, child_size.y - bar);
                    position.y += bar;
                }
            }
            if (is_root && rectangle.size.x <= 0 && rectangle.size.y <= 0)
                child_size = parent_size;
        } else if (const auto* node2d = node_cast<Node2D>(&node)) {
            position = position + node2d->position;
        }

        Vector2 child_position = position;
        Vector2 child_extent = child_size;
        const auto* scroll = node_cast<ScrollBox>(&node);
        if (scroll) {
            Rect2 viewport{position, child_size};
            if (!clip_stack_.empty()) {
                Rect2 intersection{};
                if (!intersect_rect(viewport, clip_stack_.back(), intersection))
                    viewport = {{0, 0}, {0, 0}};
                else viewport = intersection;
            }
            clip_stack_.push_back(viewport);
            child_position = position - scroll->scroll_offset;
            child_extent = scroll->content_size();
        }
        for (std::size_t i = 0; i < node.children().size(); ++i) {
            if (scene_child_is_active(node, i))
                self(self, *node.children()[i], child_position, child_extent, false);
        }
        if (scroll) {
            clip_stack_.pop_back();
            if (scroll->show_scrollbar) {
                const Vector2 content = scroll->content_size();
                const Vector2 maximum = scroll->max_scroll_offset();
                const real_t thickness = 8.0f;
                if (scroll->vertical_scrolling && maximum.y > 0 && content.y > 0) {
                    const real_t length = std::max(thickness,
                        child_size.y * child_size.y / content.y);
                    const real_t range = std::max(1.0f, child_size.y - length);
                    const real_t y = position.y + range * scroll->scroll_offset.y / maximum.y;
                    if (!draw_quad(&node, 12, {{position.x + child_size.x - thickness, y},
                            {thickness, length}}, theme ? theme->focus : Color{0.72f,0.12f,0.16f,1},
                            nullptr, nullptr, error)) { ok = false; return; }
                }
                if (scroll->horizontal_scrolling && maximum.x > 0 && content.x > 0) {
                    const real_t length = std::max(thickness,
                        child_size.x * child_size.x / content.x);
                    const real_t range = std::max(1.0f, child_size.x - length);
                    const real_t x = position.x + range * scroll->scroll_offset.x / maximum.x;
                    if (!draw_quad(&node, 13, {{x, position.y + child_size.y - thickness},
                            {length, thickness}}, theme ? theme->focus : Color{0.72f,0.12f,0.16f,1},
                            nullptr, nullptr, error)) { ok = false; return; }
                }
            }
        }
    };

    visit(visit, root, {}, Vector2{static_cast<real_t>(width_), static_cast<real_t>(height_)}, true);
    if (!ok) return false;
    prune(seen);
    error.clear();
    return true;
}

} // namespace proteus
