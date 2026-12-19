# Engine file service

The optional `Proteus::proteus-filesystem-sdl2` target provides a stable C ABI
over SDL2 `SDL_RWops`. It is available when the selected Engine build resolves
SDL2; builds without SDL2 remain independent.

Include `<proteus/file.h>` and link the CMake target. The API reads complete
binary files, writes complete binary files, queries readable-file existence and
size, and releases buffers returned by `proteus_file_read_all`. Read buffers
are allocated by the library and must be freed with `proteus_file_free`.
Failures return a `ProteusFileResult`; `proteus_file_error()` returns SDL's
calling-thread error string.

SDL's Android asset support can read packaged assets by their SDL-visible path.
Writes require a path writable on the selected platform; callers should use the
platform's application data directory where appropriate. The service does not
join paths, create directories, canonicalize paths, or make writes atomic, and
it does not provide asynchronous I/O or directory enumeration.

Host tests cover binary and empty files, size and existence queries, invalid
inputs, missing files, and buffer ownership. The installed package is also
tested from an independent C-only consumer. Wii U and PS3 C consumers compile
and link against their SDK SDL2 libraries; those binaries have not been run on
hardware.
