# Portable core services

`Proteus::proteus-engine` remains usable without SDL2. Its C ABI includes the
runtime version, endianness query, a monotonic nanosecond clock, and basic
severity-tagged logging to `stderr`.

`proteus_time_monotonic_ns()` has an unspecified origin and is only meaningful
for measuring elapsed time. It is not a wall clock and must not be serialized
as a calendar timestamp. `proteus_log_write()` accepts DEBUG, INFO, WARNING,
and ERROR levels, treats the message as data, and returns failure for an
invalid level, null message, or stream error. The current logger has no filter,
callback, or asynchronous queue.

The Linux core test checks monotonic nondecreasing samples and valid/invalid
logging inputs. The same C test compiles and links with the Wii U and PS3
toolchains. The target executables were not run. These services do not yet
provide sleep, threads, synchronization, allocator selection, or platform
memory telemetry.
