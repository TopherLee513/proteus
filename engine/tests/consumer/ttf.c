#include <proteus/ttf.h>

int main(void) {
    int (*open)(const char *, int) = proteus_ttf_open;
    int (*measure)(const char *, int *, int *) = proteus_ttf_measure;
    int (*render)(const char *, ProteusImage *) = proteus_ttf_render;
    int (*render_wrapped)(const char *, uint32_t, ProteusImage *) = proteus_ttf_render_wrapped;
    void (*close)(void) = proteus_ttf_close;
    const char *(*error)(void) = proteus_ttf_error;
    (void)open;
    (void)measure;
    (void)render;
    (void)render_wrapped;
    (void)close;
    (void)error;
    return 0;
}
