#ifndef PROTEUS_VIDEO_H
#define PROTEUS_VIDEO_H
#ifdef __cplusplus
extern "C" {
#endif

/**
 * Play the first video stream in path to an existing SDL_Renderer.
 * This optional FFmpeg layer is silent: it decodes and presents video frames,
 * but does not decode or synchronize audio. Returns 0 at end-of-file or after
 * a quit event; returns nonzero on open, decode, or renderer errors.
 * @param path Media file path.
 * @param sdl_renderer SDL_Renderer pointer passed as an opaque handle.
 * @return 0 on end-of-file or quit, nonzero on failure.
 */
int proteus_video_play(const char *path, void *sdl_renderer);
/** @return Last video playback error, or an empty string. */
const char *proteus_video_error(void);

#ifdef __cplusplus
}
#endif
#endif
