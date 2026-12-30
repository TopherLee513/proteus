#include <proteus/ui_sdl2.hpp>

#include <proteus/gfx_sdl2.h>
#include <proteus/image.h>
#include <proteus/mixer.h>
#include <proteus/sdl2_compat.h>
#include <proteus/ttf.h>
#include <proteus/video.h>

#include <SDL.h>

#include <algorithm>
#include <cstdint>
#include <stdio.h>
#include <cstring>
#include <string>
#include <vector>

namespace proteus {
namespace {

SDL_AudioDeviceID queued_audio_device = 0;
#if PROTEUS_UI_HAS_MIXER
bool ui_opened_mixer = false;
#endif

Uint8 color_channel(real_t value) {
    return static_cast<Uint8>(std::max(0.f, std::min(1.f, value)) * 255.f + 0.5f);
}

// PS3Dev GCC 7.2/newlib omits std::to_string unless C99 libstdc++ support is
// enabled. Format cache keys with snprintf so the same UI source builds there.
std::string decimal_string(unsigned long long value) {
    char buffer[32];
    ::snprintf(buffer, sizeof buffer, "%llu", value);
    return buffer;
}

void offset_node(const Node& node, Vector2& offset) {
    if (const auto* ui = node_cast<NodeUI>(&node)) offset = offset + ui->position;
    else if (const auto* node2d = node_cast<Node2D>(&node)) offset = offset + node2d->position;
}

std::size_t utf8_byte_offset(const std::string& text, std::size_t character_offset) {
    std::size_t characters = 0;
    for (std::size_t byte_offset = 0; byte_offset < text.size(); ++byte_offset) {
        if ((static_cast<unsigned char>(text[byte_offset]) & 0xc0u) == 0x80u) continue;
        if (characters == character_offset) return byte_offset;
        ++characters;
    }
    return text.size();
}

} // namespace

Sdl2UiRenderer::Sdl2UiRenderer(void* renderer) : renderer_(renderer) {}

Sdl2UiRenderer::~Sdl2UiRenderer() {
    for (auto& item : textures_) if (item.second.native) SDL_DestroyTexture(static_cast<SDL_Texture*>(item.second.native));
    for (auto& item : labels_) if (item.second) SDL_DestroyTexture(static_cast<SDL_Texture*>(item.second));
#if PROTEUS_UI_HAS_TTF
    if (font_size_ > 0) proteus_ttf_close();
#endif
}

bool Sdl2UiRenderer::available() const { return renderer_ != nullptr; }

bool Sdl2UiRenderer::handle_event(const void* raw_event, SceneTree& scene,
                                  Vector2 viewport_size, SceneDisplayTarget display) {
    if (!raw_event) return false;
    const auto& event = *static_cast<const SDL_Event*>(raw_event);
    if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
        const bool handled = scene.pointer_down(
            {static_cast<real_t>(event.button.x), static_cast<real_t>(event.button.y)},
            viewport_size, display);
        if (scene.has_text_focus()) SDL_StartTextInput();
        else SDL_StopTextInput();
        return handled;
    }
    if (event.type == SDL_MOUSEWHEEL) {
        int mouse_x = 0, mouse_y = 0;
        SDL_GetMouseState(&mouse_x, &mouse_y);
        const real_t direction = event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1.0f : 1.0f;
        return scene.scroll_at({static_cast<real_t>(mouse_x), static_cast<real_t>(mouse_y)},
            static_cast<real_t>(event.wheel.x) * direction,
            static_cast<real_t>(event.wheel.y) * direction, viewport_size, display);
    }
    if (event.type == SDL_TEXTINPUT) return scene.text_input(event.text.text);
    if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_TAB) {
        const bool backwards = (event.key.keysym.mod & KMOD_SHIFT) != 0;
        const bool handled = scene.focus_next_control(display, backwards);
        if (scene.has_text_focus()) SDL_StartTextInput();
        else SDL_StopTextInput();
        return handled;
    }
    if (event.type == SDL_KEYDOWN && scene.has_text_focus()) {
        if (event.key.keysym.sym == SDLK_BACKSPACE) return scene.text_backspace();
        const bool extend = (event.key.keysym.mod & KMOD_SHIFT) != 0;
        if (event.key.keysym.sym == SDLK_LEFT) return scene.text_move_cursor(-1, extend);
        if (event.key.keysym.sym == SDLK_RIGHT) return scene.text_move_cursor(1, extend);
        if (event.key.keysym.sym == SDLK_HOME) return scene.text_move_cursor_to_boundary(false, extend);
        if (event.key.keysym.sym == SDLK_END) return scene.text_move_cursor_to_boundary(true, extend);
        if (event.key.keysym.sym == SDLK_DELETE) return scene.text_delete_forward();
        if (event.key.keysym.sym == SDLK_a &&
            (event.key.keysym.mod & (KMOD_CTRL | KMOD_GUI)) != 0)
            return scene.text_select_all();
        if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER)
            return scene.text_submit();
    }
    return false;
}

bool Sdl2UiRenderer::set_font(const std::string& path, int point_size, std::string& error) {
#if PROTEUS_UI_HAS_TTF
    for (auto& item : labels_) if (item.second) SDL_DestroyTexture(static_cast<SDL_Texture*>(item.second));
    labels_.clear();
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
    error = "SDL2_ttf is unavailable for this target";
    return false;
#endif
}

bool Sdl2UiRenderer::draw(const Node& root, std::string& error) {
    return draw_display(root, SceneDisplayTarget::Primary, error);
}

bool Sdl2UiRenderer::draw_display(const Node& root, SceneDisplayTarget display,
                                  std::string& error) {
    if (display != SceneDisplayTarget::Primary && display != SceneDisplayTarget::WiiUGamePad) {
        error = "Unknown scene display target";
        return false;
    }
    if (!renderer_) {
        error = "SDL_Renderer is null";
        return false;
    }
    auto* renderer = static_cast<SDL_Renderer*>(renderer_);
    bool ok = true;
    std::string failure;
    int output_width = 0, output_height = 0;
    SDL_GetRendererOutputSize(renderer, &output_width, &output_height);
    auto visit = [&](auto&& self, const Node& node, Vector2 parent_position, Vector2 parent_size,
                     bool in_gamepad) -> void {
        if (!ok || !node.visible) return;
        const Theme* active_theme = nullptr;
        for (const Node* owner = &node; owner && !active_theme; owner = owner->parent())
            if (const auto* control = node_cast<NodeUI>(owner)) active_theme = control->theme.get();
        if (node_cast<WiiUGamePadViewport>(&node)) {
            if (display == SceneDisplayTarget::Primary || in_gamepad) return;
            for (std::size_t index = 0; index < node.children().size(); ++index)
                if (scene_child_is_active(node, index))
                    self(self, *node.children()[index], {}, Vector2{static_cast<real_t>(output_width),
                                               static_cast<real_t>(output_height)}, true);
            return;
        }
        if (display == SceneDisplayTarget::WiiUGamePad && !in_gamepad) {
            for (std::size_t index = 0; index < node.children().size(); ++index)
                if (scene_child_is_active(node, index))
                    self(self, *node.children()[index], parent_position, parent_size, false);
            return;
        }
        Vector2 position = parent_position;
        Vector2 child_size = parent_size;
        if (const auto* ui = node_cast<NodeUI>(&node)) {
            const auto rectangle = resolve_control_rect(*ui, parent_position, parent_size);
            position = rectangle.position;
            child_size = rectangle.size;
            if (&node == &root && rectangle.size.x <= 0 && rectangle.size.y <= 0) child_size = parent_size;
        } else offset_node(node, position);
        if (const auto* texture_rect = node_cast<TextureRect>(&node)) {
            if (!texture_rect->texture_path.empty() && child_size.x > 0 && child_size.y > 0) {
#if PROTEUS_UI_HAS_IMAGE
                auto found = textures_.find(texture_rect);
                if (found == textures_.end() || found->second.path != texture_rect->texture_path) {
                    if (found != textures_.end()) {
                        if (found->second.native) SDL_DestroyTexture(static_cast<SDL_Texture*>(found->second.native));
                        textures_.erase(found);
                    }
                    ProteusImage image{};
                    if (proteus_image_load(texture_rect->texture_path.c_str(), &image) != 0) {
                        failure = proteus_image_error();
                        ok = false;
                        return;
                    }
                    const int image_width = static_cast<int>(image.width);
                    const int image_height = static_cast<int>(image.height);
                    void* native = nullptr;
                    const auto created = proteus_gfx_sdl2_create_texture_rgba8(renderer_, image.rgba,
                        static_cast<uint32_t>(image.width), static_cast<uint32_t>(image.height),
                        static_cast<uint32_t>(image.width) * 4u, &native);
                    proteus_image_free(&image);
                    if (created != PROTEUS_GFX_SDL2_OK) {
                        failure = SDL_GetError();
                        ok = false;
                        return;
                    }
                    found = textures_.emplace(texture_rect, TextureCacheEntry{texture_rect->texture_path, native,
                        image_width, image_height}).first;
                }
                // Match the common Godot TextureRect stretch modes. Image dimensions are
                // retained in the cache; all calculations remain in logical pixels.
                float width = child_size.x, height = child_size.y;
                const auto mode = texture_rect->aspect_mode;
                const float source_width = static_cast<float>(found->second.width);
                const float source_height = static_cast<float>(found->second.height);
                if (mode != TextureRect::AspectMode::Ignore && source_width > 0 && source_height > 0) {
                    const float sx = width / source_width, sy = height / source_height;
                    const float scale = mode == TextureRect::AspectMode::Cover ? std::max(sx, sy) : std::min(sx, sy);
                    width = source_width * scale;
                    height = source_height * scale;
                }
                float x = position.x, y = position.y;
                if (mode == TextureRect::AspectMode::KeepCentered || mode == TextureRect::AspectMode::Cover) {
                    x += (child_size.x - width) * .5f;
                    y += (child_size.y - height) * .5f;
                }
                SDL_Rect destination{static_cast<int>(x), static_cast<int>(y),
                    static_cast<int>(width), static_cast<int>(height)};
                SDL_Rect previous_clip{};
                const bool had_clip = SDL_RenderIsClipEnabled(renderer) == SDL_TRUE;
                if (had_clip) SDL_RenderGetClipRect(renderer, &previous_clip);
                if (mode == TextureRect::AspectMode::Cover) {
                    SDL_Rect control_clip{static_cast<int>(position.x), static_cast<int>(position.y),
                        static_cast<int>(child_size.x), static_cast<int>(child_size.y)};
                    SDL_RenderSetClipRect(renderer, &control_clip);
                }
                if (SDL_RenderCopy(renderer, static_cast<SDL_Texture*>(found->second.native), nullptr, &destination) != 0) {
                    if (mode == TextureRect::AspectMode::Cover)
                        SDL_RenderSetClipRect(renderer, had_clip ? &previous_clip : nullptr);
                    failure = SDL_GetError();
                    ok = false;
                    return;
                }
                if (mode == TextureRect::AspectMode::Cover)
                    SDL_RenderSetClipRect(renderer, had_clip ? &previous_clip : nullptr);
#else
                failure = "SDL2_image is unavailable; TextureRect cannot load image files on this target";
                ok = false;
                return;
#endif
            }
        } else if (const auto* color_rect = node_cast<ColorRect>(&node)) {
            SDL_Rect rectangle{static_cast<int>(position.x), static_cast<int>(position.y),
                static_cast<int>(child_size.x), static_cast<int>(child_size.y)};
            SDL_SetRenderDrawColor(renderer, color_channel(color_rect->color.r),
                color_channel(color_rect->color.g), color_channel(color_rect->color.b),
                color_channel(color_rect->color.a));
            if (SDL_RenderFillRect(renderer, &rectangle) != 0) {
                failure = SDL_GetError(); ok = false; return;
            }
        } else if (const auto* panel = node_cast<Panel>(&node)) {
            SDL_Rect rectangle{static_cast<int>(position.x), static_cast<int>(position.y),
                static_cast<int>(child_size.x), static_cast<int>(child_size.y)};
            const auto background = active_theme ? active_theme->panel_background : panel->background_color;
            const auto border = active_theme ? active_theme->panel_border : panel->border_color;
            SDL_SetRenderDrawColor(renderer, color_channel(background.r), color_channel(background.g),
                color_channel(background.b), color_channel(background.a));
            if (SDL_RenderFillRect(renderer, &rectangle) != 0) {
                failure = SDL_GetError(); ok = false; return;
            }
            SDL_SetRenderDrawColor(renderer, color_channel(border.r), color_channel(border.g),
                color_channel(border.b), color_channel(border.a));
            const auto width = active_theme ? active_theme->border_width : panel->border_width;
            for (int edge = 0; edge < std::max(1, static_cast<int>(width)); ++edge) {
                SDL_Rect outline{rectangle.x + edge, rectangle.y + edge,
                    std::max(0, rectangle.w - edge * 2), std::max(0, rectangle.h - edge * 2)};
                SDL_RenderDrawRect(renderer, &outline);
            }
        } else if (const auto* tabs = node_cast<TabContainer>(&node); tabs && !tabs->children().empty()) {
            const auto count = tabs->children().size();
            const int header_height = static_cast<int>(std::max<real_t>(0,
                std::min(tabs->tab_bar_height, child_size.y)));
            for (std::size_t index = 0; index < count; ++index) {
                const int left = static_cast<int>(position.x + child_size.x * index / count);
                const int right = static_cast<int>(position.x + child_size.x * (index + 1) / count);
                SDL_Rect tab{left, static_cast<int>(position.y), std::max(0, right - left), header_height};
                const Color fill = index == tabs->current_tab
                    ? (active_theme ? active_theme->focus : Color{0.72f, 0.18f, 0.20f, 1})
                    : Color{0.17f, 0.175f, 0.185f, 1};
                SDL_SetRenderDrawColor(renderer, color_channel(fill.r), color_channel(fill.g),
                    color_channel(fill.b), color_channel(fill.a));
                if (SDL_RenderFillRect(renderer, &tab) != 0) {
                    failure = SDL_GetError(); ok = false; return;
                }
                if (tabs->focused && index == tabs->current_tab && tab.w > 3 && tab.h > 3) {
                    const Color focus = active_theme ? active_theme->text : Color{0.96f, 0.95f, 0.92f, 1};
                    SDL_SetRenderDrawColor(renderer, color_channel(focus.r), color_channel(focus.g),
                        color_channel(focus.b), color_channel(focus.a));
                    SDL_Rect outline{tab.x + 1, tab.y + 1, tab.w - 2, tab.h - 2};
                    if (SDL_RenderDrawRect(renderer, &outline) != 0) {
                        failure = SDL_GetError(); ok = false; return;
                    }
                }
#if PROTEUS_UI_HAS_TTF
                if (font_size_ > 0 && index < tabs->children().size()) {
                    const std::string& title = tabs->children()[index]->name;
                    const std::string cache_key = "tab:" + title;
                    auto text_texture = labels_.find(cache_key);
                    if (text_texture == labels_.end()) {
                        ProteusImage image{};
                        if (proteus_ttf_render(title.c_str(), &image) != 0) {
                            failure = proteus_ttf_error(); ok = false; return;
                        }
                        SDL_Texture* native_text = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                            SDL_TEXTUREACCESS_STATIC, image.width, image.height);
                        if (!native_text || SDL_UpdateTexture(native_text, nullptr, image.rgba,
                                                              image.width * 4) != 0) {
                            if (native_text) SDL_DestroyTexture(native_text);
                            proteus_image_free(&image);
                            failure = SDL_GetError(); ok = false; return;
                        }
                        SDL_SetTextureBlendMode(native_text, SDL_BLENDMODE_BLEND);
                        text_texture = labels_.emplace(cache_key, native_text).first;
                        proteus_image_free(&image);
                    }
                    int text_width = 0, text_height = 0;
                    SDL_QueryTexture(static_cast<SDL_Texture*>(text_texture->second), nullptr, nullptr,
                                     &text_width, &text_height);
                    const float scale = std::min(1.0f, std::min(
                        static_cast<float>(std::max(0, tab.w - 10)) / std::max(1, text_width),
                        static_cast<float>(std::max(0, tab.h - 4)) / std::max(1, text_height)));
                    const int width = static_cast<int>(text_width * scale);
                    const int height = static_cast<int>(text_height * scale);
                    const Color text_color = active_theme ? active_theme->text : Color{1, 1, 1, 1};
                    SDL_SetTextureColorMod(static_cast<SDL_Texture*>(text_texture->second),
                        color_channel(text_color.r), color_channel(text_color.g), color_channel(text_color.b));
                    SDL_Rect text_rect{tab.x + (tab.w - width) / 2,
                        tab.y + (tab.h - height) / 2, width, height};
                    if (width > 0 && height > 0 && SDL_RenderCopy(renderer,
                            static_cast<SDL_Texture*>(text_texture->second), nullptr, &text_rect) != 0) {
                        failure = SDL_GetError(); ok = false; return;
                    }
                }
#endif
            }
        } else if (const auto* check_box = node_cast<CheckBox>(&node)) {
            SDL_Rect square{static_cast<int>(position.x),
                static_cast<int>(position.y + std::max(0.0f, (child_size.y - 22.0f) * 0.5f)),
                22, 22};
            SDL_SetRenderDrawColor(renderer, 30, 32, 36, 255);
            SDL_RenderFillRect(renderer, &square);
            SDL_SetRenderDrawColor(renderer, 223, 216, 208, 255);
            SDL_RenderDrawRect(renderer, &square);
            if (check_box->checked) {
                SDL_Rect mark{square.x + 5, square.y + 5, 12, 12};
                const Color accent = active_theme ? active_theme->focus : Color{0.92f, 0.28f, 0.22f, 1};
                SDL_SetRenderDrawColor(renderer, color_channel(accent.r), color_channel(accent.g),
                    color_channel(accent.b), color_channel(accent.a));
                SDL_RenderFillRect(renderer, &mark);
            }
            if (!check_box->text.empty()) {
#if PROTEUS_UI_HAS_TTF
                if (font_size_ <= 0) {
                    failure = "CheckBox has text but Sdl2UiRenderer::set_font was not called";
                    ok = false;
                    return;
                }
                auto label = labels_.find(check_box->text);
                if (label == labels_.end()) {
                    ProteusImage image{};
                    if (proteus_ttf_render(check_box->text.c_str(), &image) != 0) {
                        failure = proteus_ttf_error(); ok = false; return;
                    }
                    SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                        SDL_TEXTUREACCESS_STATIC, image.width, image.height);
                    if (!texture || SDL_UpdateTexture(texture, nullptr, image.rgba, image.width * 4) != 0) {
                        if (texture) SDL_DestroyTexture(texture);
                        proteus_image_free(&image);
                        failure = SDL_GetError(); ok = false; return;
                    }
                    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
                    label = labels_.emplace(check_box->text, texture).first;
                    proteus_image_free(&image);
                }
                int text_width = 0, text_height = 0;
                SDL_QueryTexture(static_cast<SDL_Texture*>(label->second), nullptr, nullptr,
                    &text_width, &text_height);
                if (active_theme) SDL_SetTextureColorMod(static_cast<SDL_Texture*>(label->second),
                    color_channel(active_theme->text.r), color_channel(active_theme->text.g),
                    color_channel(active_theme->text.b));
                SDL_Rect text_rect{square.x + square.w + 8,
                    square.y + (square.h - text_height) / 2, text_width, text_height};
                if (SDL_RenderCopy(renderer, static_cast<SDL_Texture*>(label->second), nullptr,
                        &text_rect) != 0) { failure = SDL_GetError(); ok = false; return; }
#else
                failure = "SDL2_ttf is unavailable; CheckBox text cannot be rendered on this target";
                ok = false;
                return;
#endif
            }
        } else if (const auto* list = node_cast<ItemList>(&node)) {
            SDL_Rect viewport{static_cast<int>(position.x), static_cast<int>(position.y),
                std::max(0, static_cast<int>(child_size.x)), std::max(0, static_cast<int>(child_size.y))};
            SDL_Rect old_clip{};
            const bool had_clip = SDL_RenderIsClipEnabled(renderer) == SDL_TRUE;
            if (had_clip) {
                SDL_RenderGetClipRect(renderer, &old_clip);
                const int right = std::min(viewport.x + viewport.w, old_clip.x + old_clip.w);
                const int bottom = std::min(viewport.y + viewport.h, old_clip.y + old_clip.h);
                viewport.x = std::max(viewport.x, old_clip.x);
                viewport.y = std::max(viewport.y, old_clip.y);
                viewport.w = std::max(0, right - viewport.x);
                viewport.h = std::max(0, bottom - viewport.y);
            }
            SDL_RenderSetClipRect(renderer, &viewport);
            const Color normal = active_theme ? active_theme->button_normal : Color{0.17f, 0.175f, 0.185f, 1};
            const Color selected = active_theme ? active_theme->focus : Color{0.55f, 0.085f, 0.12f, 1};
            const Color foreground = active_theme ? active_theme->text : Color{0.95f, 0.95f, 0.94f, 1};
            for (std::size_t index = 0; index < list->items.size(); ++index) {
                const int top = static_cast<int>(position.y + index * list->row_height);
                if (top >= position.y + child_size.y || top + list->row_height <= position.y) continue;
                SDL_Rect row{static_cast<int>(position.x), top,
                    std::max(0, static_cast<int>(child_size.x)), std::max(1, static_cast<int>(list->row_height))};
                const Color fill = static_cast<int>(index) == list->selected ? selected : normal;
                SDL_SetRenderDrawColor(renderer, color_channel(fill.r), color_channel(fill.g),
                    color_channel(fill.b), color_channel(fill.a));
                SDL_RenderFillRect(renderer, &row);
#if PROTEUS_UI_HAS_TTF
                if (!list->items[index].empty()) {
                    if (font_size_ <= 0) {
                        failure = "ItemList has text but Sdl2UiRenderer::set_font was not called";
                        ok = false; SDL_RenderSetClipRect(renderer, had_clip ? &old_clip : nullptr); return;
                    }
                    auto label = labels_.find(list->items[index]);
                    if (label == labels_.end()) {
                        ProteusImage image{};
                        if (proteus_ttf_render(list->items[index].c_str(), &image) != 0) {
                            failure = proteus_ttf_error(); ok = false;
                            SDL_RenderSetClipRect(renderer, had_clip ? &old_clip : nullptr); return;
                        }
                        SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                            SDL_TEXTUREACCESS_STATIC, image.width, image.height);
                        if (!texture || SDL_UpdateTexture(texture, nullptr, image.rgba, image.width * 4) != 0) {
                            if (texture) SDL_DestroyTexture(texture);
                            proteus_image_free(&image); failure = SDL_GetError(); ok = false;
                            SDL_RenderSetClipRect(renderer, had_clip ? &old_clip : nullptr); return;
                        }
                        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
                        label = labels_.emplace(list->items[index], texture).first;
                        proteus_image_free(&image);
                    }
                    int text_width = 0, text_height = 0;
                    SDL_QueryTexture(static_cast<SDL_Texture*>(label->second), nullptr, nullptr,
                        &text_width, &text_height);
                    SDL_SetTextureColorMod(static_cast<SDL_Texture*>(label->second),
                        color_channel(foreground.r), color_channel(foreground.g), color_channel(foreground.b));
                    SDL_Rect text{row.x + 8, row.y + (row.h - text_height) / 2,
                        std::min(text_width, std::max(0, row.w - 16)), text_height};
                    SDL_RenderCopy(static_cast<SDL_Renderer*>(renderer),
                        static_cast<SDL_Texture*>(label->second), nullptr, &text);
                }
#else
                if (!list->items[index].empty()) {
                    failure = "SDL2_ttf is unavailable; ItemList text cannot be rendered on this target";
                    ok = false; SDL_RenderSetClipRect(renderer, had_clip ? &old_clip : nullptr); return;
                }
#endif
            }
            SDL_RenderSetClipRect(renderer, had_clip ? &old_clip : nullptr);
            if (list->focused) {
                SDL_SetRenderDrawColor(renderer, color_channel(selected.r), color_channel(selected.g),
                    color_channel(selected.b), color_channel(selected.a));
                SDL_RenderDrawRect(renderer, &viewport);
            }
        } else if (const auto* button = node_cast<Button>(&node)) {
            SDL_Rect rectangle{static_cast<int>(position.x), static_cast<int>(position.y),
                static_cast<int>(child_size.x), static_cast<int>(child_size.y)};
            const auto color = button->focused && active_theme ? active_theme->focus :
                (button->hovered || button->focused)
                    ? (active_theme ? active_theme->button_hover : button->hover_color)
                    : (active_theme ? active_theme->button_normal : button->normal_color);
            SDL_SetRenderDrawColor(renderer, color_channel(color.r), color_channel(color.g),
                color_channel(color.b), color_channel(color.a));
            if (SDL_RenderFillRect(renderer, &rectangle) != 0) {
                failure = SDL_GetError();
                ok = false;
                return;
            }
            const Color border = active_theme ? active_theme->panel_border : Color{0.28f, 0.29f, 0.31f, 1};
            SDL_SetRenderDrawColor(renderer, color_channel(border.r), color_channel(border.g),
                color_channel(border.b), color_channel(border.a));
            SDL_RenderDrawRect(renderer, &rectangle);
            if (!button->text.empty()) {
#if PROTEUS_UI_HAS_TTF
                if (font_size_ <= 0) {
                    failure = "Button has text but Sdl2UiRenderer::set_font was not called";
                    ok = false;
                    return;
                }
                const int padding = std::max(0, static_cast<int>(active_theme
                    ? active_theme->button_padding : 12.0f));
                const auto wrap_width = static_cast<uint32_t>(std::max(1, rectangle.w - padding * 2));
                const auto cache_key = button->text + "\x1f" "button-wrap=" + decimal_string(wrap_width);
                auto label = labels_.find(cache_key);
                if (label == labels_.end()) {
                    ProteusImage image{};
                    if (proteus_ttf_render_wrapped(button->text.c_str(), wrap_width, &image) != 0) {
                        failure = proteus_ttf_error();
                        ok = false;
                        return;
                    }
                    SDL_Texture* text_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                        SDL_TEXTUREACCESS_STATIC, image.width, image.height);
                    if (!text_texture || SDL_UpdateTexture(text_texture, nullptr, image.rgba, image.width * 4) != 0) {
                        if (text_texture) SDL_DestroyTexture(text_texture);
                        proteus_image_free(&image);
                        failure = SDL_GetError();
                        ok = false;
                        return;
                    }
                    SDL_SetTextureBlendMode(text_texture, SDL_BLENDMODE_BLEND);
                    label = labels_.emplace(cache_key, text_texture).first;
                    proteus_image_free(&image);
                }
                int label_width = 0, label_height = 0;
                SDL_QueryTexture(static_cast<SDL_Texture*>(label->second), nullptr, nullptr, &label_width, &label_height);
                if (active_theme) SDL_SetTextureColorMod(static_cast<SDL_Texture*>(label->second),
                    color_channel(active_theme->text.r), color_channel(active_theme->text.g),
                    color_channel(active_theme->text.b));
                SDL_Rect text_rect{rectangle.x + std::max(0, (rectangle.w - label_width) / 2),
                    rectangle.y + std::max(0, (rectangle.h - label_height) / 2), label_width, label_height};
                SDL_Rect content_clip{rectangle.x + padding, rectangle.y + padding,
                    std::max(0, rectangle.w - padding * 2), std::max(0, rectangle.h - padding * 2)};
                SDL_Rect previous_clip{};
                const bool had_clip = SDL_RenderIsClipEnabled(renderer) == SDL_TRUE;
                if (had_clip) SDL_RenderGetClipRect(renderer, &previous_clip);
                SDL_RenderSetClipRect(renderer, &content_clip);
                const int copy_result = SDL_RenderCopy(renderer,
                    static_cast<SDL_Texture*>(label->second), nullptr, &text_rect);
                SDL_RenderSetClipRect(renderer, had_clip ? &previous_clip : nullptr);
                if (copy_result != 0) {
                    failure = SDL_GetError();
                    ok = false;
                    return;
                }
#else
                failure = "SDL2_ttf is unavailable; Button text cannot be rendered on this target";
                ok = false;
                return;
#endif
            }
        } else if (const auto* label = node_cast<Label>(&node)) {
            if (!label->text.empty()) {
#if PROTEUS_UI_HAS_TTF
                if (font_size_ <= 0) {
                    failure = "Label has text but Sdl2UiRenderer::set_font was not called";
                    ok = false;
                    return;
                }
                const auto cache_key = label->autowrap
                    ? label->text + "\x1fwrap=" + decimal_string(static_cast<unsigned long long>(
                        std::max(1, static_cast<int>(child_size.x)))) : label->text;
                auto text_texture = labels_.find(cache_key);
                if (text_texture == labels_.end()) {
                    ProteusImage image{};
                    const auto render_result = label->autowrap
                        ? proteus_ttf_render_wrapped(label->text.c_str(),
                            static_cast<uint32_t>(std::max(1, static_cast<int>(child_size.x))), &image)
                        : proteus_ttf_render(label->text.c_str(), &image);
                    if (render_result != 0) {
                        failure = proteus_ttf_error();
                        ok = false;
                        return;
                    }
                    SDL_Texture* native_text = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                        SDL_TEXTUREACCESS_STATIC, image.width, image.height);
                    if (!native_text || SDL_UpdateTexture(native_text, nullptr, image.rgba,
                                                          image.width * 4) != 0) {
                        if (native_text) SDL_DestroyTexture(native_text);
                        proteus_image_free(&image);
                        failure = SDL_GetError();
                        ok = false;
                        return;
                    }
                    SDL_SetTextureBlendMode(native_text, SDL_BLENDMODE_BLEND);
                    text_texture = labels_.emplace(cache_key, native_text).first;
                    proteus_image_free(&image);
                }
                int text_width = 0, text_height = 0;
                SDL_QueryTexture(static_cast<SDL_Texture*>(text_texture->second), nullptr, nullptr,
                                 &text_width, &text_height);
                if (active_theme) SDL_SetTextureColorMod(static_cast<SDL_Texture*>(text_texture->second),
                    color_channel(active_theme->text.r), color_channel(active_theme->text.g),
                    color_channel(active_theme->text.b));
                SDL_Rect text_rect{static_cast<int>(position.x),
                    static_cast<int>(position.y + std::max(0.f,
                        (child_size.y - static_cast<float>(text_height)) * .5f)),
                    text_width, text_height};
                if (SDL_RenderCopy(renderer, static_cast<SDL_Texture*>(text_texture->second),
                                   nullptr, &text_rect) != 0) {
                    failure = SDL_GetError();
                    ok = false;
                    return;
                }
#else
                failure = "SDL2_ttf is unavailable; Label text cannot be rendered on this target";
                ok = false;
                return;
#endif
            }
        } else if (const auto* line_edit = node_cast<LineEdit>(&node)) {
            SDL_Rect rectangle{static_cast<int>(position.x), static_cast<int>(position.y),
                static_cast<int>(child_size.x), static_cast<int>(child_size.y)};
            const auto background = active_theme ? active_theme->button_normal : Color{0.12f, 0.10f, 0.11f, 1};
            const auto border = line_edit->focused && active_theme ? active_theme->focus :
                (active_theme ? active_theme->panel_border : Color{0.42f, 0.16f, 0.18f, 1});
            SDL_SetRenderDrawColor(renderer, color_channel(background.r), color_channel(background.g),
                color_channel(background.b), color_channel(background.a));
            if (SDL_RenderFillRect(renderer, &rectangle) != 0) {
                failure = SDL_GetError(); ok = false; return;
            }
            SDL_SetRenderDrawColor(renderer, color_channel(border.r), color_channel(border.g),
                color_channel(border.b), color_channel(border.a));
            if (SDL_RenderDrawRect(renderer, &rectangle) != 0) {
                failure = SDL_GetError(); ok = false; return;
            }
            const bool showing_placeholder = line_edit->text.empty();
            const std::string& visible_text = showing_placeholder ? line_edit->placeholder : line_edit->text;
            if (!visible_text.empty()) {
#if PROTEUS_UI_HAS_TTF
                if (font_size_ <= 0) {
                    failure = "LineEdit text requires Sdl2UiRenderer::set_font";
                    ok = false; return;
                }
                auto text_texture = labels_.find(visible_text);
                if (text_texture == labels_.end()) {
                    ProteusImage image{};
                    if (proteus_ttf_render(visible_text.c_str(), &image) != 0) {
                        failure = proteus_ttf_error(); ok = false; return;
                    }
                    SDL_Texture* native_text = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                        SDL_TEXTUREACCESS_STATIC, image.width, image.height);
                    if (!native_text || SDL_UpdateTexture(native_text, nullptr, image.rgba,
                                                          image.width * 4) != 0) {
                        if (native_text) SDL_DestroyTexture(native_text);
                        proteus_image_free(&image);
                        failure = SDL_GetError(); ok = false; return;
                    }
                    SDL_SetTextureBlendMode(native_text, SDL_BLENDMODE_BLEND);
                    text_texture = labels_.emplace(visible_text, native_text).first;
                    proteus_image_free(&image);
                }
                int text_width = 0, text_height = 0;
                SDL_QueryTexture(static_cast<SDL_Texture*>(text_texture->second), nullptr, nullptr,
                                 &text_width, &text_height);
                const auto text_color = active_theme ? active_theme->text : Color{0.94f, 0.92f, 0.90f, 1};
                SDL_SetTextureColorMod(static_cast<SDL_Texture*>(text_texture->second),
                    color_channel(text_color.r), color_channel(text_color.g), color_channel(text_color.b));
                SDL_SetTextureAlphaMod(static_cast<SDL_Texture*>(text_texture->second),
                    showing_placeholder ? 150 : 255);
                const auto measure_text = [](const std::string& value) {
                    if (value.empty()) return 0;
                    ProteusImage measured{};
                    if (proteus_ttf_render(value.c_str(), &measured) != 0) return 0;
                    const int width = measured.width;
                    proteus_image_free(&measured);
                    return width;
                };
                const int visible_width = std::max(0, rectangle.w - 14);
                int text_scroll_x = 0;
                int cursor_pixel = 0;
                if (line_edit->focused && !showing_placeholder) {
                    const auto cursor_byte = utf8_byte_offset(line_edit->text,
                                                               line_edit->cursor_position);
                    cursor_pixel = measure_text(line_edit->text.substr(0, cursor_byte));
                    text_scroll_x = std::max(0, cursor_pixel - visible_width + 4);
                }
                SDL_Rect source_text{text_scroll_x, 0,
                    std::max(0, std::min(visible_width, text_width - text_scroll_x)), text_height};
                SDL_Rect text_rect{rectangle.x + 7,
                    rectangle.y + std::max(0, (rectangle.h - text_height) / 2),
                    source_text.w, text_height};
                SDL_Rect text_clip{rectangle.x + 5, rectangle.y + 2,
                    std::max(0, rectangle.w - 10), std::max(0, rectangle.h - 4)};
                SDL_Rect previous_clip{};
                const bool had_previous_clip = SDL_RenderIsClipEnabled(renderer) == SDL_TRUE;
                if (had_previous_clip) {
                    SDL_RenderGetClipRect(renderer, &previous_clip);
                    const int clip_right = std::min(text_clip.x + text_clip.w,
                                                    previous_clip.x + previous_clip.w);
                    const int clip_bottom = std::min(text_clip.y + text_clip.h,
                                                     previous_clip.y + previous_clip.h);
                    text_clip.x = std::max(text_clip.x, previous_clip.x);
                    text_clip.y = std::max(text_clip.y, previous_clip.y);
                    text_clip.w = std::max(0, clip_right - text_clip.x);
                    text_clip.h = std::max(0, clip_bottom - text_clip.y);
                }
                if (SDL_RenderSetClipRect(renderer, &text_clip) != 0) {
                    failure = SDL_GetError(); ok = false; return;
                }
                if (line_edit->focused && !showing_placeholder && line_edit->selection_active) {
                    const auto selection_start = std::min(line_edit->cursor_position,
                                                          line_edit->selection_anchor);
                    const auto selection_end = std::max(line_edit->cursor_position,
                                                        line_edit->selection_anchor);
                    const auto start_byte = utf8_byte_offset(line_edit->text, selection_start);
                    const auto end_byte = utf8_byte_offset(line_edit->text, selection_end);
                    const int before_width = measure_text(line_edit->text.substr(0, start_byte));
                    const int selected_width = measure_text(line_edit->text.substr(
                        start_byte, end_byte - start_byte));
                    const auto selection_color = active_theme ? active_theme->focus : Color{0.72f, 0.18f, 0.20f, 1};
                    SDL_SetRenderDrawColor(renderer, color_channel(selection_color.r),
                        color_channel(selection_color.g), color_channel(selection_color.b), 210);
                    SDL_Rect selected_rect{text_rect.x + before_width - text_scroll_x, text_rect.y,
                        selected_width, text_height};
                    SDL_RenderFillRect(renderer, &selected_rect);
                }
                if (source_text.w > 0 && SDL_RenderCopy(renderer,
                                   static_cast<SDL_Texture*>(text_texture->second), &source_text,
                                   &text_rect) != 0) {
                    failure = SDL_GetError();
                    SDL_RenderSetClipRect(renderer, had_previous_clip ? &previous_clip : nullptr);
                    ok = false; return;
                }
                if (line_edit->focused && !showing_placeholder) {
                    const int cursor_x = text_rect.x + cursor_pixel - text_scroll_x;
                    SDL_SetRenderDrawColor(renderer, color_channel(text_color.r), color_channel(text_color.g),
                        color_channel(text_color.b), color_channel(text_color.a));
                    SDL_RenderDrawLine(renderer, cursor_x, text_rect.y,
                        cursor_x, text_rect.y + text_height);
                } else if (line_edit->focused && showing_placeholder) {
                    const auto text_color = active_theme ? active_theme->text : Color{0.94f, 0.92f, 0.90f, 1};
                    SDL_SetRenderDrawColor(renderer, color_channel(text_color.r), color_channel(text_color.g),
                        color_channel(text_color.b), color_channel(text_color.a));
                    const int cursor_x = rectangle.x + 7;
                    SDL_RenderDrawLine(renderer, cursor_x, text_rect.y, cursor_x, text_rect.y + text_height);
                }
                SDL_RenderSetClipRect(renderer, had_previous_clip ? &previous_clip : nullptr);
#else
                failure = "SDL2_ttf is unavailable; LineEdit text cannot be rendered on this target";
                ok = false; return;
#endif
            }
            if (line_edit->focused && line_edit->text.empty() &&
                line_edit->placeholder.empty() && font_size_ > 0) {
                const auto cursor_color = active_theme ? active_theme->text : Color{0.94f, 0.92f, 0.90f, 1};
                SDL_SetRenderDrawColor(renderer, color_channel(cursor_color.r),
                    color_channel(cursor_color.g), color_channel(cursor_color.b),
                    color_channel(cursor_color.a));
                const int cursor_x = rectangle.x + 7;
                const int cursor_y = rectangle.y + std::max(0, (rectangle.h - font_size_) / 2);
                SDL_RenderDrawLine(renderer, cursor_x, cursor_y, cursor_x, cursor_y + font_size_);
            }
        }
        Vector2 child_parent_position = position;
        Vector2 child_parent_size = child_size;
        const auto* scroll_box = node_cast<ScrollBox>(&node);
        SDL_Rect previous_clip{};
        const bool had_clip = SDL_RenderIsClipEnabled(renderer) == SDL_TRUE;
        bool pushed_scroll_clip = false;
        if (scroll_box) {
            const auto maximum = scroll_box->max_scroll_offset();
            if (scroll_box->scroll_offset.x > maximum.x || scroll_box->scroll_offset.y > maximum.y)
                (void)const_cast<ScrollBox*>(scroll_box)->set_scroll_offset(scroll_box->scroll_offset);
            SDL_Rect viewport{static_cast<int>(position.x), static_cast<int>(position.y),
                std::max(0, static_cast<int>(child_size.x)), std::max(0, static_cast<int>(child_size.y))};
            if (had_clip) {
                SDL_RenderGetClipRect(renderer, &previous_clip);
                const int right = std::min(viewport.x + viewport.w, previous_clip.x + previous_clip.w);
                const int bottom = std::min(viewport.y + viewport.h, previous_clip.y + previous_clip.h);
                viewport.x = std::max(viewport.x, previous_clip.x);
                viewport.y = std::max(viewport.y, previous_clip.y);
                viewport.w = std::max(0, right - viewport.x);
                viewport.h = std::max(0, bottom - viewport.y);
            }
            SDL_RenderSetClipRect(renderer, &viewport);
            pushed_scroll_clip = true;
            child_parent_position = position - scroll_box->scroll_offset;
            child_parent_size = scroll_box->content_size();
        }
        for (std::size_t index = 0; index < node.children().size(); ++index)
            if (scene_child_is_active(node, index))
                self(self, *node.children()[index], child_parent_position, child_parent_size, in_gamepad);
        if (pushed_scroll_clip) {
            SDL_RenderSetClipRect(renderer, had_clip ? &previous_clip : nullptr);
            const auto content = scroll_box->content_size();
            if (scroll_box->show_scrollbar && content.y > child_size.y && child_size.y > 0) {
                const float track_height = static_cast<float>(child_size.y);
                const float thumb_height = std::max(18.0f, track_height * static_cast<float>(child_size.y) /
                    static_cast<float>(content.y));
                const float travel = std::max(0.0f, track_height - thumb_height);
                const auto maximum = scroll_box->max_scroll_offset();
                const float thumb_y = static_cast<float>(position.y) +
                    (maximum.y > 0 ? travel * static_cast<float>(scroll_box->scroll_offset.y / maximum.y) : 0.0f);
                const Color track = active_theme ? active_theme->panel_border : Color{0.28f, 0.29f, 0.31f, 1};
                const Color thumb = active_theme ? active_theme->focus : Color{0.55f, 0.085f, 0.12f, 1};
                SDL_SetRenderDrawColor(renderer, color_channel(track.r), color_channel(track.g),
                    color_channel(track.b), color_channel(track.a));
                SDL_Rect track_rect{static_cast<int>(position.x + child_size.x - 6),
                    static_cast<int>(position.y), 6, static_cast<int>(child_size.y)};
                SDL_RenderFillRect(renderer, &track_rect);
                SDL_SetRenderDrawColor(renderer, color_channel(thumb.r), color_channel(thumb.g),
                    color_channel(thumb.b), color_channel(thumb.a));
                SDL_Rect thumb_rect{track_rect.x, static_cast<int>(thumb_y), 6,
                    static_cast<int>(thumb_height)};
                SDL_RenderFillRect(renderer, &thumb_rect);
            }
            if (scroll_box->show_scrollbar && content.x > child_size.x && child_size.x > 0) {
                const float track_width = static_cast<float>(child_size.x);
                const float thumb_width = std::max(18.0f, track_width * static_cast<float>(child_size.x) /
                    static_cast<float>(content.x));
                const float travel = std::max(0.0f, track_width - thumb_width);
                const auto maximum = scroll_box->max_scroll_offset();
                const float thumb_x = static_cast<float>(position.x) +
                    (maximum.x > 0 ? travel * static_cast<float>(scroll_box->scroll_offset.x / maximum.x) : 0.0f);
                const Color track = active_theme ? active_theme->panel_border : Color{0.28f, 0.29f, 0.31f, 1};
                const Color thumb = active_theme ? active_theme->focus : Color{0.55f, 0.085f, 0.12f, 1};
                SDL_SetRenderDrawColor(renderer, color_channel(track.r), color_channel(track.g),
                    color_channel(track.b), color_channel(track.a));
                SDL_Rect track_rect{static_cast<int>(position.x),
                    static_cast<int>(position.y + child_size.y - 6), static_cast<int>(child_size.x), 6};
                SDL_RenderFillRect(renderer, &track_rect);
                SDL_SetRenderDrawColor(renderer, color_channel(thumb.r), color_channel(thumb.g),
                    color_channel(thumb.b), color_channel(thumb.a));
                SDL_Rect thumb_rect{static_cast<int>(thumb_x), track_rect.y,
                    static_cast<int>(thumb_width), 6};
                SDL_RenderFillRect(renderer, &thumb_rect);
            }
        }
    };
    visit(visit, root, {}, Vector2{static_cast<real_t>(output_width),
                                   static_cast<real_t>(output_height)}, false);
    error = ok ? std::string{} : failure;
    return ok;
}

bool play_audio_stream(const AudioStreamPlayer& player, std::string& error) {
    if (player.output_route.kind != AudioOutputRouteKind::Main) {
        error = "Selected controller/GamePad audio route is not implemented by this SDL2 audio backend";
        return false;
    }
    if (player.stream.path.empty()) {
        error = "AudioStreamPlayer has no file path";
        return false;
    }
    const char* extension = SDL_strrchr(player.stream.path.c_str(), '.');
    const bool mp3 = extension && SDL_strcasecmp(extension, ".mp3") == 0;
    if (mp3) {
#if PROTEUS_UI_HAS_MIXER
        if (!proteus_mixer_is_open()) {
            if (proteus_mixer_open(44100, 2, 2048) != 0) {
                error = proteus_mixer_error();
                return false;
            }
            ui_opened_mixer = true;
        }
        if (proteus_mixer_play_mp3_loop(player.stream.path.c_str(), player.looping ? -1 : 0) != 0) {
            error = proteus_mixer_error();
            return false;
        }
        error.clear();
        return true;
#else
        error = "MP3 playback requires SDL2_mixer with an MP3 decoder on this target";
        return false;
#endif
    }
    if (extension && SDL_strcasecmp(extension, ".wav") != 0) {
        error = "AudioStreamPlayer currently supports WAV, or MP3 when SDL2_mixer is available";
        return false;
    }
#if PROTEUS_UI_HAS_MIXER
    if (player.looping) {
        if (!proteus_mixer_is_open()) {
            if (proteus_mixer_open(44100, 2, 2048) != 0) {
                error = proteus_mixer_error();
                return false;
            }
            ui_opened_mixer = true;
        }
        if (proteus_mixer_play_loop(player.stream.path.c_str(), -1) != 0) {
            error = proteus_mixer_error();
            return false;
        }
        error.clear();
        return true;
    }
#else
    if (player.looping) {
        error = "WAV loop playback requires SDL2_mixer on this target";
        return false;
    }
#endif
    stop_audio_stream();
    SDL_AudioSpec wav_spec{};
    Uint8* wav_data = nullptr;
    Uint32 wav_length = 0;
    if (!SDL_LoadWAV(player.stream.path.c_str(), &wav_spec, &wav_data, &wav_length)) {
        error = SDL_GetError();
        return false;
    }
    queued_audio_device = SDL_OpenAudioDevice(nullptr, 0, &wav_spec, nullptr, 0);
    if (!queued_audio_device || SDL_QueueAudio(queued_audio_device, wav_data, wav_length) != 0) {
        error = SDL_GetError();
        SDL_FreeWAV(wav_data);
        stop_audio_stream();
        return false;
    }
    SDL_FreeWAV(wav_data);
    SDL_PauseAudioDevice(queued_audio_device, 0);
    error.clear();
    return true;
}

bool AudioStreamPlayer::play(std::string& error) const {
    return play_audio_stream(*this, error);
}

void stop_audio_stream() {
    if (queued_audio_device) {
        SDL_ClearQueuedAudio(queued_audio_device);
        SDL_CloseAudioDevice(queued_audio_device);
        queued_audio_device = 0;
    }
#if PROTEUS_UI_HAS_MIXER
    if (ui_opened_mixer) {
        proteus_mixer_close();
        ui_opened_mixer = false;
    } else {
        proteus_mixer_stop();
    }
#endif
}

bool play_video_stream_to_completion(const VideoStreamPlayer& player,
                                     void* renderer, std::string& error) {
#if PROTEUS_UI_HAS_VIDEO
    if (player.stream.path.empty()) {
        error = "VideoStreamPlayer has no file path";
        return false;
    }
    if (proteus_video_play(player.stream.path.c_str(), renderer) != 0) {
        error = proteus_video_error();
        return false;
    }
    error.clear();
    return true;
#else
    (void)player;
    (void)renderer;
    error = "FFmpeg video decoding is unavailable for this target";
    return false;
#endif
}

bool VideoStreamPlayer::play_to_completion(void* renderer, std::string& error) const {
    return play_video_stream_to_completion(*this, renderer, error);
}

} // namespace proteus
