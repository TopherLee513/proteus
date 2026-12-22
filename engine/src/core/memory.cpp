#include <proteus/memory.h>

#include <cstdint>
#include <cstdlib>
#include <limits>

extern "C" void* proteus_memory_alloc_aligned(size_t size, size_t alignment) {
    if (alignment < sizeof(void*) || (alignment & (alignment - 1)) != 0)
        return nullptr;
    if (size == 0) size = 1;
    constexpr size_t header_size = sizeof(void*);
    if (alignment - 1 > std::numeric_limits<size_t>::max() - header_size ||
        size > std::numeric_limits<size_t>::max() - header_size - (alignment - 1))
        return nullptr;

    void* base = std::malloc(size + header_size + alignment - 1);
    if (!base) return nullptr;
    const uintptr_t raw = reinterpret_cast<uintptr_t>(base) + header_size;
    const uintptr_t mask = static_cast<uintptr_t>(alignment - 1);
    if (raw > std::numeric_limits<uintptr_t>::max() - mask) {
        std::free(base);
        return nullptr;
    }
    const uintptr_t aligned = (raw + mask) & ~mask;
    auto** owner = reinterpret_cast<void**>(aligned - header_size);
    *owner = base;
    return reinterpret_cast<void*>(aligned);
}

extern "C" void proteus_memory_free_aligned(void* memory) {
    if (!memory) return;
    auto** owner = reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(memory) - sizeof(void*));
    std::free(*owner);
}
