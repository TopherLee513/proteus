#ifndef PROTEUS_MIXER_H
#define PROTEUS_MIXER_H
#ifdef __cplusplus
extern "C" {
#endif
/* Open the SDL_mixer device. Returns 0 on success. */
int proteus_mixer_open(int frequency, int channels, int chunksize);
void proteus_mixer_close(void);
/* Load a WAV and start it. The previous chunk is released. Returns 0 on success. */
int proteus_mixer_play(const char *path);
/** Stream an MP3 using the target SDL_mixer decoder. Returns 0 on success. */
int proteus_mixer_play_mp3(const char *path);
const char *proteus_mixer_error(void);
#ifdef __cplusplus
}
#endif
#endif
