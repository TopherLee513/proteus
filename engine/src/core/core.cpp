#include <proteus/core.h>
#include <chrono>
#include <cstdint>
#include <cstdio>

namespace {
const char *log_level_name(ProteusLogLevel level) {
    switch (level) {
    case PROTEUS_LOG_DEBUG: return "DEBUG";
    case PROTEUS_LOG_INFO: return "INFO";
    case PROTEUS_LOG_WARNING: return "WARNING";
    case PROTEUS_LOG_ERROR: return "ERROR";
    default: return nullptr;
    }
}
}

const char *proteus_version(void) { return PROTEUS_ENGINE_VERSION; }
int proteus_is_little_endian(void) {
    const std::uint16_t value = 1;
    return *reinterpret_cast<const unsigned char *>(&value) == 1;
}

uint64_t proteus_time_monotonic_ns(void) {
    using Clock = std::chrono::steady_clock;
    static const Clock::time_point origin = Clock::now();
    const auto now = Clock::now() - origin;
    return static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(now).count());
}

int proteus_log_write(ProteusLogLevel level, const char *message) {
    const char *name = log_level_name(level);
    if (!name || !message) return -1;
    if (std::fprintf(stderr, "[Proteus][%s] %s\n", name, message) < 0) return -1;
    return std::fflush(stderr) == 0 ? 0 : -1;
}
