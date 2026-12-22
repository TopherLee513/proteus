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
toolchains. The target executables were not run.

The optional aligned-memory API in `proteus/memory.h` returns allocations using
a caller-selected power-of-two alignment and frees them through the matching
Engine function. It avoids `posix_memalign`, which is missing from some console
SDK environments. It does not flush or invalidate GPU caches, select memory
heaps, report free system RAM, or impose a global budget.

Graphics cache operations remain backend-owned. See
[`memory-cache-coherency.md`](memory-cache-coherency.md) for the current GX,
GX2, RSX, and Linux behavior and the unresolved PS3 CPU-to-RSX visibility
question. The Engine does not expose a generic cache-maintenance function.

`memory_aligned_alloc` covers pointer, 16-, 32-, 64-, 256-, and 4096-byte
alignment on the host, zero-size allocation, invalid alignment, and overflow.
The GameCube, Wii, Wii U, and PS3 C probes compile and link; an independent
installed C consumer links and runs on Linux.
