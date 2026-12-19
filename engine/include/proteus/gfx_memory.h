#ifndef PROTEUS_GFX_MEMORY_H
#define PROTEUS_GFX_MEMORY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Bytes tracked by one native graphics backend. A zero budget means unlimited. */
typedef struct ProteusGfxMemoryStats {
    uint32_t budget_bytes;
    uint32_t current_bytes;
    uint32_t peak_bytes;
} ProteusGfxMemoryStats;

#ifdef __cplusplus
}
#endif

#endif
