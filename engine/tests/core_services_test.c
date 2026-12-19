#include <proteus/core.h>

int main(void) {
    uint64_t previous = proteus_time_monotonic_ns();
    unsigned int i;
    for (i = 0; i < 10000; ++i) {
        const uint64_t current = proteus_time_monotonic_ns();
        if (current < previous) return 1;
        previous = current;
    }
    if (proteus_log_write(PROTEUS_LOG_INFO, "core service probe") != 0) return 2;
    if (proteus_log_write((ProteusLogLevel)99, "invalid severity") != -1) return 3;
    if (proteus_log_write(PROTEUS_LOG_ERROR, 0) != -1) return 4;
    return 0;
}
