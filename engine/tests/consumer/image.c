#include <proteus/image.h>

int main(void) {
    int (*load)(const char *, ProteusImage *) = proteus_image_load;
    int (*load_memory)(const void *, size_t, ProteusImage *) =
        proteus_image_load_memory;
    void (*release)(ProteusImage *) = proteus_image_free;
    const char *(*error)(void) = proteus_image_error;
    (void)load;
    (void)load_memory;
    (void)release;
    (void)error;
    return 0;
}
