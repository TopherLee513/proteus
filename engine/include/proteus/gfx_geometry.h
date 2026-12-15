#ifndef PROTEUS_GFX_GEOMETRY_H
#define PROTEUS_GFX_GEOMETRY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** 2D vertex with normalized UVs and RGBA8 color. */
typedef struct ProteusGfxVertex2D {
    float x, y;
    float u, v;
    uint8_t rgba[4];
} ProteusGfxVertex2D;

/** 3D vertex in right-handed coordinates with OpenGL clip-space conventions. */
typedef struct ProteusGfxVertex3D {
    float x, y, z;
    float u, v;
    uint8_t rgba[4];
} ProteusGfxVertex3D;

#ifdef __cplusplus
}
#endif

#endif
