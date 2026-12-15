#ifndef PROTEUS_MIXER_H
#define PROTEUS_MIXER_H
#ifdef __cplusplus
extern "C" {
#endif
/* Open the SDL_mixer device. Returns 0 on success. */
int proteus_mixer_open(int frequency, int channels, int chunksize);
void proteus_mixer_close(void);
/** Stop and release the currently loaded Mix_Chunk or Mix_Music. */
void proteus_mixer_stop(void);
/** Return 1 when proteus_mixer_open has an active SDL_mixer device. */
int proteus_mixer_is_open(void);
/* Load a WAV and start it. The previous chunk is released. Returns 0 on success. */
int proteus_mixer_play(const char *path);
/** Load a WAV and play it the requested number of additional times; -1 loops forever. */
int proteus_mixer_play_loop(const char *path, int loops);
/** Stream an MP3 using the target SDL_mixer decoder. Returns 0 on success. */
int proteus_mixer_play_mp3(const char *path);
/** Load an MP3 and play it the requested number of additional times; -1 loops forever. */
int proteus_mixer_play_mp3_loop(const char *path, int loops);
const char *proteus_mixer_error(void);
#ifdef __cplusplus
}
#endif
#endif
