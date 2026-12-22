#include <proteus/memory.h>

#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const size_t alignments[] = {sizeof(void*), 16, 32, 64, 256, 4096};
    uint8_t pattern[257];
    uint8_t check[257];
    size_t index;
    for (index = 0; index < sizeof(pattern); ++index)
        pattern[index] = (uint8_t)(index * 37u + 11u);

    for (index = 0; index < sizeof(alignments) / sizeof(alignments[0]); ++index) {
        const size_t alignment = alignments[index];
        void* memory = proteus_memory_alloc_aligned(sizeof(pattern), alignment);
        if (!memory || ((uintptr_t)memory % alignment) != 0) {
            fprintf(stderr, "allocation does not satisfy %u-byte alignment\n",
                    (unsigned)alignment);
            return 1;
        }
        memcpy(memory, pattern, sizeof(pattern));
        memcpy(check, memory, sizeof(check));
        if (memcmp(pattern, check, sizeof(pattern)) != 0) return 2;
        proteus_memory_free_aligned(memory);
    }

    void* zero = proteus_memory_alloc_aligned(0, 64);
    if (!zero) return 3;
    ((uint8_t*)zero)[0] = 0x5a;
    proteus_memory_free_aligned(zero);
    proteus_memory_free_aligned(NULL);
    if (proteus_memory_alloc_aligned(10, 0) != NULL ||
        proteus_memory_alloc_aligned(10, 3) != NULL ||
        proteus_memory_alloc_aligned(10, sizeof(void*) / 2) != NULL ||
        proteus_memory_alloc_aligned(SIZE_MAX, 64) != NULL)
        return 4;
    return 0;
}
