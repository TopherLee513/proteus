#pragma once

#include <proteus/scene.hpp>

#include <string>
#include <unordered_map>

namespace proteus {

/** SDL2 renderer for the portable 2D Control, TextureRect, and Button nodes. */
class Sdl2UiRenderer {
public:
    explicit Sdl2UiRenderer(void* sdl_renderer);
    ~Sdl2UiRenderer();
    Sdl2UiRenderer(const Sdl2UiRenderer&) = delete;
    Sdl2UiRenderer& operator=(const Sdl2UiRenderer&) = delete;

    bool set_font(const std::string& path, int point_size, std::string& error);
    bool draw(const Node& root, std::string& error);
    /** Route SDL mouse, text, and editing-key events to a SceneTree. */
    bool handle_event(const void* sdl_event, SceneTree& scene, Vector2 viewport_size,
                      SceneDisplayTarget display = SceneDisplayTarget::Primary);
    /** Draw only the selected scene display. The GamePad variant draws the
     * children of WiiUGamePadViewport and omits that subtree from the primary.
     */
    bool draw_display(const Node& root, SceneDisplayTarget display, std::string& error);
    bool available() const;

private:
    struct TextureCacheEntry { std::string path; void* native = nullptr; int width = 0; int height = 0; };
    void* renderer_ = nullptr;
    std::unordered_map<const TextureRect*, TextureCacheEntry> textures_;
    std::unordered_map<std::string, void*> labels_;
    std::string font_path_;
    int font_size_ = 0;
};

/** Play an AudioStreamPlayer through SDL_mixer when the target has that port. */
bool play_audio_stream(const AudioStreamPlayer& player, std::string& error);
/** Stop playback started through play_audio_stream and release its SDL device. */
void stop_audio_stream();

/** Decode and present a VideoStreamPlayer to completion when FFmpeg is enabled.
 * This operation is synchronous and is not suitable for per-frame game-loop use.
 */
bool play_video_stream_to_completion(const VideoStreamPlayer& player,
                                     void* sdl_renderer, std::string& error);

} // namespace proteus
