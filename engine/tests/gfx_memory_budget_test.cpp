#include "../src/gfx/memory_budget.hpp"

#include <cstdlib>
#include <limits>
#include <atomic>
#include <thread>
#include <vector>

int main() {
    proteus::gfx::MemoryBudget budget;
    ProteusGfxMemoryStats stats{};

    if (!budget.reserve(64) || !budget.reserve(32)) return EXIT_FAILURE;
    budget.get_stats(&stats);
    if (stats.budget_bytes != 0 || stats.current_bytes != 96 || stats.peak_bytes != 96)
        return EXIT_FAILURE;
    if (!budget.set_limit(128) || budget.reserve(33) || budget.reserve(0) ||
        budget.reserve(static_cast<uint64_t>(std::numeric_limits<uint32_t>::max()) + 1u))
        return EXIT_FAILURE;
    if (budget.set_limit(95)) return EXIT_FAILURE;

    budget.release(32);
    if (!budget.set_limit(64) || budget.reserve(1)) return EXIT_FAILURE;
    budget.release(64);
    if (!budget.set_limit(0) || !budget.reserve(1024)) return EXIT_FAILURE;
    budget.get_stats(&stats);
    if (stats.budget_bytes != 0 || stats.current_bytes != 1024 || stats.peak_bytes != 1024)
        return EXIT_FAILURE;
    budget.release(1024);
    budget.get_stats(&stats);
    if (stats.current_bytes != 0 || stats.peak_bytes != 1024) return EXIT_FAILURE;

    proteus::gfx::MemoryBudget concurrent;
    if (!concurrent.set_limit(1000)) return EXIT_FAILURE;
    std::atomic<bool> start{false};
    std::atomic<uint32_t> successes{0};
    std::vector<std::thread> workers;
    for (unsigned i = 0; i < 4; ++i) {
        workers.emplace_back([&]() {
            while (!start.load(std::memory_order_acquire)) {}
            if (concurrent.reserve(500)) successes.fetch_add(1, std::memory_order_relaxed);
        });
    }
    start.store(true, std::memory_order_release);
    for (auto &worker : workers) worker.join();
    concurrent.get_stats(&stats);
    if (successes.load(std::memory_order_relaxed) != 2 || stats.current_bytes != 1000)
        return EXIT_FAILURE;
    concurrent.release(1000);
    concurrent.get_stats(&stats);
    return stats.current_bytes == 0 && stats.peak_bytes == 1000
        ? EXIT_SUCCESS : EXIT_FAILURE;
}
