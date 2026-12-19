#ifndef PROTEUS_FILE_H
#define PROTEUS_FILE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Result codes for the optional SDL2-backed file service. */
typedef enum ProteusFileResult {
    PROTEUS_FILE_OK = 0,
    PROTEUS_FILE_INVALID_ARGUMENT = 1,
    PROTEUS_FILE_IO_ERROR = 2,
    PROTEUS_FILE_OUT_OF_MEMORY = 3
} ProteusFileResult;

/** Read a complete file through SDL_RWops. On success the caller owns the
 * returned buffer and must release it with proteus_file_free. Empty files
 * return a non-null buffer and a size of zero. Android applications may use
 * SDL's asset paths for packaged, read-only resources.
 */
ProteusFileResult proteus_file_read_all(const char *path, uint8_t **bytes_out,
                                        size_t *size_out);
/** Write all bytes to a path opened with SDL_RWFromFile in binary mode. A null
 * data pointer is accepted only when size is zero. The caller must choose a
 * writable path for the target platform.
 */
ProteusFileResult proteus_file_write_all(const char *path, const void *data,
                                         size_t size);
/** Query the path size in bytes. Unavailable or non-seekable paths return an
 * I/O error. The output is zeroed on failure.
 */
ProteusFileResult proteus_file_size(const char *path, uint64_t *size_out);
/** Test whether SDL can open path for reading. Platform providers may differ
 * in how they treat directories and packaged assets.
 */
ProteusFileResult proteus_file_exists(const char *path);
/** Return the last SDL error string for the calling thread. */
const char *proteus_file_error(void);
/** Release a buffer returned by proteus_file_read_all. */
void proteus_file_free(void *bytes);

#ifdef __cplusplus
}
#endif

#endif
