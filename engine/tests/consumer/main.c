#include <proteus/core.h>
#include <stdio.h>

int main(void) {
    const uint64_t before = proteus_time_monotonic_ns();
    const uint64_t after = proteus_time_monotonic_ns();
    if (after < before || proteus_log_write(PROTEUS_LOG_INFO, "installed consumer") != 0)
        return 1;
    printf("Proteus %s (%s endian)\n", proteus_version(),
           proteus_is_little_endian() ? "little" : "big");
    return 0;
}
