#include <proteus/mixer.h>
#include <SDL_mixer.h>
static Mix_Chunk *playing;
static const char *mixer_error;
const char *proteus_mixer_error(void) { return mixer_error ? mixer_error : ""; }
int proteus_mixer_open(int frequency, int channels, int chunksize) {
    mixer_error = NULL;
    if (Mix_OpenAudio(frequency, MIX_DEFAULT_FORMAT, channels, chunksize) != 0) {
        mixer_error = Mix_GetError();
        return 1;
    }
    return 0;
}
void proteus_mixer_close(void) {
    if (playing) { Mix_FreeChunk(playing); playing = NULL; }
    Mix_CloseAudio();
    Mix_Quit();
}
int proteus_mixer_play(const char *path) {
    Mix_Chunk *chunk;
    mixer_error = NULL;
    chunk = Mix_LoadWAV(path);
    if (!chunk) { mixer_error = Mix_GetError(); return 1; }
    if (playing) Mix_FreeChunk(playing);
    playing = chunk;
    if (Mix_PlayChannel(-1, playing, 0) < 0) { mixer_error = Mix_GetError(); return 1; }
    return 0;
}
