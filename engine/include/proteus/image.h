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
/* Load a path and copy pixels to tightly packed RGBA. Uses SDL_image when
 * available, otherwise the Engine's optional libpng fallback (PNG files only).
 * Returns 0 on success.
 */
int proteus_image_load(const char *path, ProteusImage *out);
/* Decode in-memory PNG/JPEG/WebP supported by SDL_image, or PNG-only when the
 * libpng fallback is selected.
 */
int proteus_image_load_memory(const void *bytes, size_t size, ProteusImage *out);
void proteus_image_free(ProteusImage *image);
const char *proteus_image_error(void);
#ifdef __cplusplus
}
#endif
#endif
