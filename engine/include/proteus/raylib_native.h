#ifndef PROTEUS_RAYLIB_NATIVE_H
#define PROTEUS_RAYLIB_NATIVE_H
#include <proteus/gfx_clear.h>
#include <raylib.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Clear a caller-owned native color target using raylib's byte RGBA format.
 * On Wii U the target is a GX2ColorBuffer*. On PS3 it is a gcmContextData*
 * with an A8R8G8B8 surface bound by the caller. The caller presents the frame.
 */
ProteusGfxClearResult proteus_raylib_native_clear(void *native_target, Color color);

#ifdef __cplusplus
}
#endif
#endif
