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
#include <cstring>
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

void offset_node(const Node& node, Vector2& offset) {
    if (const auto* ui = dynamic_cast<const NodeUI*>(&node)) offset = offset + ui->position;
    else if (const auto* node2d = dynamic_cast<const Node2D*>(&node)) offset = offset + node2d->position;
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
        if (dynamic_cast<const WiiUGamePadViewport*>(&node)) {
            if (display == SceneDisplayTarget::Primary || in_gamepad) return;
            for (const auto& child : node.children())
                self(self, *child, {}, Vector2{static_cast<real_t>(output_width),
                                               static_cast<real_t>(output_height)}, true);
            return;
        }
        if (display == SceneDisplayTarget::WiiUGamePad && !in_gamepad) {
            for (const auto& child : node.children())
                self(self, *child, parent_position, parent_size, false);
            return;
        }
        Vector2 position = parent_position;
        Vector2 child_size = parent_size;
        if (const auto* ui = dynamic_cast<const NodeUI*>(&node)) {
            const auto rectangle = resolve_control_rect(*ui, parent_position, parent_size);
            position = rectangle.position;
            child_size = rectangle.size;
            if (&node == &root && rectangle.size.x <= 0 && rectangle.size.y <= 0) child_size = parent_size;
        } else offset_node(node, position);
        if (const auto* texture_rect = dynamic_cast<const TextureRect*>(&node)) {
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
        } else if (const auto* button = dynamic_cast<const Button*>(&node)) {
            SDL_Rect rectangle{static_cast<int>(position.x), static_cast<int>(position.y),
                static_cast<int>(child_size.x), static_cast<int>(child_size.y)};
            const auto color = (button->hovered || button->focused) ? button->hover_color : button->normal_color;
            SDL_SetRenderDrawColor(renderer, color_channel(color.r), color_channel(color.g),
                color_channel(color.b), color_channel(color.a));
            if (SDL_RenderFillRect(renderer, &rectangle) != 0) {
                failure = SDL_GetError();
                ok = false;
                return;
            }
            SDL_SetRenderDrawColor(renderer, 240, 225, 214, 255);
            SDL_RenderDrawRect(renderer, &rectangle);
            if (!button->text.empty()) {
#if PROTEUS_UI_HAS_TTF
                if (font_size_ <= 0) {
                    failure = "Button has text but Sdl2UiRenderer::set_font was not called";
                    ok = false;
                    return;
                }
                auto label = labels_.find(button->text);
                if (label == labels_.end()) {
                    ProteusImage image{};
                    if (proteus_ttf_render(button->text.c_str(), &image) != 0) {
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
                    label = labels_.emplace(button->text, text_texture).first;
                    proteus_image_free(&image);
                }
                int label_width = 0, label_height = 0;
                SDL_QueryTexture(static_cast<SDL_Texture*>(label->second), nullptr, nullptr, &label_width, &label_height);
                SDL_Rect text_rect{rectangle.x + std::max(0, (rectangle.w - label_width) / 2),
                    rectangle.y + std::max(0, (rectangle.h - label_height) / 2), label_width, label_height};
                if (SDL_RenderCopy(renderer, static_cast<SDL_Texture*>(label->second), nullptr, &text_rect) != 0) {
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
        } else if (const auto* label = dynamic_cast<const Label*>(&node)) {
            if (!label->text.empty()) {
#if PROTEUS_UI_HAS_TTF
                if (font_size_ <= 0) {
                    failure = "Label has text but Sdl2UiRenderer::set_font was not called";
                    ok = false;
                    return;
                }
                auto text_texture = labels_.find(label->text);
                if (text_texture == labels_.end()) {
                    ProteusImage image{};
                    if (proteus_ttf_render(label->text.c_str(), &image) != 0) {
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
                    text_texture = labels_.emplace(label->text, native_text).first;
                    proteus_image_free(&image);
                }
                int text_width = 0, text_height = 0;
                SDL_QueryTexture(static_cast<SDL_Texture*>(text_texture->second), nullptr, nullptr,
                                 &text_width, &text_height);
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
        }
        for (const auto& child : node.children()) self(self, *child, position, child_size, in_gamepad);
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
