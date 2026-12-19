#ifndef PROTEUS_CORE_H
#define PROTEUS_CORE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/** Return the runtime version as a static string. */
const char *proteus_version(void);
/** Return 1 for little endian, 0 for big endian. */
int proteus_is_little_endian(void);
/** Return monotonic elapsed time in nanoseconds. The origin is unspecified;
 * values are suitable for elapsed-time measurement, not wall-clock time.
 */
uint64_t proteus_time_monotonic_ns(void);

/** Severity for dependency-free core logging. */
typedef enum ProteusLogLevel {
    PROTEUS_LOG_DEBUG = 0,
    PROTEUS_LOG_INFO = 1,
    PROTEUS_LOG_WARNING = 2,
    PROTEUS_LOG_ERROR = 3
} ProteusLogLevel;

/** Write one message to stderr. Returns zero on success or -1 for invalid
 * input or a stream error. Messages are treated as data, not format strings.
 */
int proteus_log_write(ProteusLogLevel level, const char *message);
#ifdef __cplusplus
}
#endif
#endif
