#include <proteus/file.h>

#include <SDL.h>

#include <cstdlib>
#include <limits>

namespace {

void set_error(const char *message) {
    SDL_SetError("%s", message);
}

ProteusFileResult read_size(SDL_RWops *stream, uint64_t *size_out) {
    const Sint64 size = SDL_RWsize(stream);
    if (size < 0) return PROTEUS_FILE_IO_ERROR;
    *size_out = static_cast<uint64_t>(size);
    return PROTEUS_FILE_OK;
}

} // namespace

extern "C" ProteusFileResult proteus_file_read_all(
    const char *path, uint8_t **bytes_out, size_t *size_out) {
    if (bytes_out) *bytes_out = nullptr;
    if (size_out) *size_out = 0;
    if (!path || !*path || !bytes_out || !size_out) {
        set_error("file read requires a path and output pointers");
        return PROTEUS_FILE_INVALID_ARGUMENT;
    }

    SDL_RWops *stream = SDL_RWFromFile(path, "rb");
    if (!stream) return PROTEUS_FILE_IO_ERROR;
    uint64_t file_size = 0;
    if (read_size(stream, &file_size) != PROTEUS_FILE_OK ||
        file_size > static_cast<uint64_t>(std::numeric_limits<size_t>::max())) {
        SDL_RWclose(stream);
        set_error("file size is unavailable or exceeds addressable memory");
        return PROTEUS_FILE_IO_ERROR;
    }

    const size_t size = static_cast<size_t>(file_size);
    auto *bytes = static_cast<uint8_t *>(std::malloc(size == 0 ? 1 : size));
    if (!bytes) {
        SDL_RWclose(stream);
        set_error("unable to allocate file buffer");
        return PROTEUS_FILE_OUT_OF_MEMORY;
    }

    const size_t read = size == 0 ? 0 : SDL_RWread(stream, bytes, 1, size);
    const int close_result = SDL_RWclose(stream);
    if (read != size || close_result != 0) {
        std::free(bytes);
        if (read != size) set_error("short read while loading file");
        return PROTEUS_FILE_IO_ERROR;
    }

    *bytes_out = bytes;
    *size_out = size;
    return PROTEUS_FILE_OK;
}

extern "C" ProteusFileResult proteus_file_write_all(
    const char *path, const void *data, size_t size) {
    if (!path || !*path || (!data && size != 0)) {
        set_error("file write requires a path and data for non-empty content");
        return PROTEUS_FILE_INVALID_ARGUMENT;
    }
    SDL_RWops *stream = SDL_RWFromFile(path, "wb");
    if (!stream) return PROTEUS_FILE_IO_ERROR;
    const size_t written = size == 0 ? 0 : SDL_RWwrite(stream, data, 1, size);
    const int close_result = SDL_RWclose(stream);
    if (written != size || close_result != 0) {
        if (written != size) set_error("short write while saving file");
        return PROTEUS_FILE_IO_ERROR;
    }
    return PROTEUS_FILE_OK;
}

extern "C" ProteusFileResult proteus_file_size(const char *path, uint64_t *size_out) {
    if (size_out) *size_out = 0;
    if (!path || !*path || !size_out) {
        set_error("file size query requires a path and output pointer");
        return PROTEUS_FILE_INVALID_ARGUMENT;
    }
    SDL_RWops *stream = SDL_RWFromFile(path, "rb");
    if (!stream) return PROTEUS_FILE_IO_ERROR;
    const ProteusFileResult result = read_size(stream, size_out);
    const int close_result = SDL_RWclose(stream);
    if (result != PROTEUS_FILE_OK || close_result != 0) {
        *size_out = 0;
        if (result != PROTEUS_FILE_OK) set_error("file size is unavailable");
        return PROTEUS_FILE_IO_ERROR;
    }
    return PROTEUS_FILE_OK;
}

extern "C" ProteusFileResult proteus_file_exists(const char *path) {
    if (!path || !*path) {
        set_error("file existence query requires a path");
        return PROTEUS_FILE_INVALID_ARGUMENT;
    }
    SDL_RWops *stream = SDL_RWFromFile(path, "rb");
    if (!stream) return PROTEUS_FILE_IO_ERROR;
    return SDL_RWclose(stream) == 0 ? PROTEUS_FILE_OK : PROTEUS_FILE_IO_ERROR;
}

extern "C" const char *proteus_file_error(void) {
    return SDL_GetError();
}

extern "C" void proteus_file_free(void *bytes) {
    std::free(bytes);
}
