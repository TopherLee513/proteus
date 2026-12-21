#ifndef PROTEUS_TTF_H
#define PROTEUS_TTF_H
#include <proteus/image.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
int proteus_ttf_open(const char *path, int point_size);
/* Rasterize UTF-8 text into a tightly packed RGBA image. */
int proteus_ttf_render(const char *text, ProteusImage *out);
/* Rasterize UTF-8 text within a pixel width when the target SDL_ttf supports wrapped rendering. */
int proteus_ttf_render_wrapped(const char *text, uint32_t wrap_width, ProteusImage *out);
void proteus_ttf_close(void);
const char *proteus_ttf_error(void);
#ifdef __cplusplus
}
#endif
#endif
