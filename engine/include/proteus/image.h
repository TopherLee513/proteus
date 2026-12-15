#ifndef PROTEUS_IMAGE_H
#define PROTEUS_IMAGE_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct ProteusImage {
    int width;
    int height;
    unsigned char *rgba;
} ProteusImage;
/* Load path through SDL_image and copy the pixels to tightly packed RGBA. Returns 0 on success. */
int proteus_image_load(const char *path, ProteusImage *out);
/* Decode an in-memory PNG/JPEG/WebP supported by SDL_image. */
int proteus_image_load_memory(const void *bytes, size_t size, ProteusImage *out);
void proteus_image_free(ProteusImage *image);
const char *proteus_image_error(void);
#ifdef __cplusplus
}
#endif
#endif
