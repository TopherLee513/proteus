#ifndef PROTEUS_TTF_H
#define PROTEUS_TTF_H
#include <proteus/image.h>
#ifdef __cplusplus
extern "C" {
#endif
int proteus_ttf_open(const char *path, int point_size);
/* Rasterize UTF-8 text into a tightly packed RGBA image. */
int proteus_ttf_render(const char *text, ProteusImage *out);
void proteus_ttf_close(void);
const char *proteus_ttf_error(void);
#ifdef __cplusplus
}
#endif
#endif
