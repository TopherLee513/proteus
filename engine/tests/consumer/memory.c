#include <proteus/memory.h>

#include <stdint.h>

int main(void) {
    void* memory = proteus_memory_alloc_aligned(257, 64);
    if (!memory || ((uintptr_t)memory % 64) != 0) return 1;
    ((uint8_t*)memory)[0] = 0x2a;
    if (((uint8_t*)memory)[0] != 0x2a) {
        proteus_memory_free_aligned(memory);
        return 2;
    }
    proteus_memory_free_aligned(memory);
    return 0;
}
