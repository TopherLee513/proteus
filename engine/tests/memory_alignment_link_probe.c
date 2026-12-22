#include <proteus/memory.h>

#include <stdint.h>

int main(void) {
    void* memory = proteus_memory_alloc_aligned(31, 32);
    if (!memory || ((uintptr_t)memory % 32) != 0) return 1;
    proteus_memory_free_aligned(memory);
    return 0;
}
