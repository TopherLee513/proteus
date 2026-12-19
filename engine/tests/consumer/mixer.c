#include <proteus/mixer.h>

int main(void) {
    int (*open)(int, int, int) = proteus_mixer_open;
    void (*close)(void) = proteus_mixer_close;
    void (*stop)(void) = proteus_mixer_stop;
    int (*is_open)(void) = proteus_mixer_is_open;
    int (*play_wav)(const char *) = proteus_mixer_play;
    int (*play_wav_loop)(const char *, int) = proteus_mixer_play_loop;
    int (*play_mp3)(const char *) = proteus_mixer_play_mp3;
    int (*play_mp3_loop)(const char *, int) = proteus_mixer_play_mp3_loop;
    const char *(*error)(void) = proteus_mixer_error;
    (void)open;
    (void)close;
    (void)stop;
    (void)is_open;
    (void)play_wav;
    (void)play_wav_loop;
    (void)play_mp3;
    (void)play_mp3_loop;
    (void)error;
    return 0;
}
