#ifndef PROTEUS_GFX_MEMORY_BUDGET_HPP
#define PROTEUS_GFX_MEMORY_BUDGET_HPP

#include <proteus/gfx_memory.h>

#include <atomic>
#include <cstdint>
#include <limits>

namespace proteus::gfx {

class MemoryBudget {
public:
    bool set_limit(uint32_t bytes) noexcept {
        Lock lock(mutex_);
        if (bytes != 0 && current_ > bytes) return false;
        limit_ = bytes;
        return true;
    }

    bool reserve(uint64_t bytes) noexcept {
        if (bytes == 0 || bytes > std::numeric_limits<uint32_t>::max()) return false;
        const uint32_t amount = static_cast<uint32_t>(bytes);
        Lock lock(mutex_);
        if (amount > std::numeric_limits<uint32_t>::max() - current_) return false;
        const uint32_t next = current_ + amount;
        if (limit_ != 0 && next > limit_) return false;
        current_ = next;
        if (peak_ < next) peak_ = next;
        return true;
    }

    void release(uint64_t bytes) noexcept {
        if (bytes == 0 || bytes > std::numeric_limits<uint32_t>::max()) return;
        Lock lock(mutex_);
        const uint32_t amount = static_cast<uint32_t>(bytes);
        if (amount <= current_) current_ -= amount;
    }

    void get_stats(ProteusGfxMemoryStats *stats) const noexcept {
        if (!stats) return;
        Lock lock(mutex_);
        stats->budget_bytes = limit_;
        stats->current_bytes = current_;
        stats->peak_bytes = peak_;
    }

private:
    class Lock {
    public:
        explicit Lock(std::atomic_flag &mutex) noexcept : mutex_(mutex) {
            while (mutex_.test_and_set(std::memory_order_acquire)) {}
        }
        ~Lock() { mutex_.clear(std::memory_order_release); }
        Lock(const Lock &) = delete;
        Lock &operator=(const Lock &) = delete;
    private:
        std::atomic_flag &mutex_;
    };

    mutable std::atomic_flag mutex_ = ATOMIC_FLAG_INIT;
    uint32_t limit_ = 0;
    uint32_t current_ = 0;
    uint32_t peak_ = 0;
};

} // namespace proteus::gfx

#endif
