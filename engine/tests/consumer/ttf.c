#include <proteus/ttf.h>

int main(void) {
    int (*open)(const char *, int) = proteus_ttf_open;
    int (*render)(const char *, ProteusImage *) = proteus_ttf_render;
    void (*close)(void) = proteus_ttf_close;
    const char *(*error)(void) = proteus_ttf_error;
    (void)open;
    (void)render;
    (void)close;
    (void)error;
    return 0;
}
