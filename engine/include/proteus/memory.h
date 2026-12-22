#ifndef PROTEUS_MEMORY_H
#define PROTEUS_MEMORY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Allocate a byte buffer with power-of-two alignment.
 * Alignment must be at least sizeof(void*). A zero byte request returns a
 * valid one-byte allocation. Returns NULL for invalid alignment or overflow.
 */
void* proteus_memory_alloc_aligned(size_t size, size_t alignment);
/** Release only buffers returned by proteus_memory_alloc_aligned. NULL is safe. */
void proteus_memory_free_aligned(void* memory);

#ifdef __cplusplus
}
#endif

#endif
