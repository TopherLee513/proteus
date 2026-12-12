#include <proteus/mixer.h>
#include <SDL_mixer.h>
static Mix_Chunk *playing;
static Mix_Music *music;
static int channel = -1;
static const char *mixer_error;
const char *proteus_mixer_error(void) { return mixer_error ? mixer_error : ""; }
int proteus_mixer_open(int frequency, int channels, int chunksize) {
    mixer_error = nullptr;
    if (Mix_OpenAudio(frequency, MIX_DEFAULT_FORMAT, channels, chunksize) != 0) {
        mixer_error = Mix_GetError();
        return 1;
    }
    return 0;
}
static void stop_playback(void) {
    if (playing) {
        if (channel >= 0 && Mix_GetChunk(channel) == playing) Mix_HaltChannel(channel);
        Mix_FreeChunk(playing);
        playing = nullptr;
        channel = -1;
    }
    if (music) {
        Mix_HaltMusic();
        Mix_FreeMusic(music);
        music = nullptr;
    }
}
void proteus_mixer_close(void) {
    stop_playback();
    Mix_CloseAudio();
    Mix_Quit();
}
int proteus_mixer_play(const char *path) {
    Mix_Chunk *chunk;
    mixer_error = nullptr;
    chunk = Mix_LoadWAV(path);
    if (!chunk) { mixer_error = Mix_GetError(); return 1; }
    stop_playback();
    channel = Mix_PlayChannel(-1, chunk, 0);
    if (channel < 0) { Mix_FreeChunk(chunk); mixer_error = Mix_GetError(); return 1; }
    playing = chunk;
    return 0;
}
int proteus_mixer_play_mp3(const char *path) {
    mixer_error = nullptr;
    if (!(Mix_Init(MIX_INIT_MP3) & MIX_INIT_MP3)) {
        mixer_error = Mix_GetError();
        return 1;
    }
    SDL_RWops *source = SDL_RWFromFile(path, "rb");
    if (!source) { mixer_error = SDL_GetError(); return 1; }
    Mix_Music *track = Mix_LoadMUSType_RW(source, MUS_MP3, 1);
    if (!track) { mixer_error = Mix_GetError(); return 1; }
    stop_playback();
    if (Mix_PlayMusic(track, 0) != 0) { Mix_FreeMusic(track); mixer_error = Mix_GetError(); return 1; }
    music = track;
    return 0;
}
