#include <proteus/image.h>

#include <SDL.h>
#include <png.h>

#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

struct PngReadState {
    const uint8_t* bytes;
    size_t size;
    size_t offset;
    uint8_t* pixels;
    png_bytep* rows;
    char error[256];
};

char image_error[256] = "";

void png_read_bytes(png_structp png, png_bytep output, png_size_t count) {
    auto* state = static_cast<PngReadState*>(png_get_io_ptr(png));
    if (!state || count > state->size - state->offset) {
        png_error(png, "truncated PNG data");
        return;
    }
    std::memcpy(output, state->bytes + state->offset, count);
    state->offset += count;
}

void png_error_handler(png_structp png, png_const_charp message) {
    auto* state = static_cast<PngReadState*>(png_get_error_ptr(png));
    if (state) ::snprintf(state->error, sizeof(state->error), "%s",
                             message ? message : "PNG decode failed");
    longjmp(png_jmpbuf(png), 1);
}

void png_warning_handler(png_structp, png_const_charp) {}

int decode_png(const uint8_t* bytes, size_t size, ProteusImage* output) {
    auto* state = static_cast<PngReadState*>(std::calloc(1, sizeof(PngReadState)));
    if (!state) {
        ::snprintf(image_error, sizeof(image_error), "out of memory allocating PNG decoder state");
        return 1;
    }
    state->bytes = bytes;
    state->size = size;
    ::snprintf(state->error, sizeof(state->error), "PNG decode failed");
    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, state,
                                              png_error_handler, png_warning_handler);
    if (!png) {
        std::free(state);
        ::snprintf(image_error, sizeof(image_error), "could not allocate PNG decoder");
        return 1;
    }
    png_infop info = png_create_info_struct(png);
    if (!info) {
        png_destroy_read_struct(&png, nullptr, nullptr);
        std::free(state);
        ::snprintf(image_error, sizeof(image_error), "could not allocate PNG metadata");
        return 1;
    }
    if (setjmp(png_jmpbuf(png))) {
        std::free(state->rows);
        std::free(state->pixels);
        ::snprintf(image_error, sizeof(image_error), "%s", state->error);
        png_destroy_read_struct(&png, &info, nullptr);
        std::free(state);
        return 1;
    }

    png_set_read_fn(png, state, png_read_bytes);
    png_read_info(png, info);
    const png_uint_32 width = png_get_image_width(png, info);
    const png_uint_32 height = png_get_image_height(png, info);
    const int color_type = png_get_color_type(png, info);
    const int bit_depth = png_get_bit_depth(png, info);
    if (width == 0 || height == 0 || width > INT_MAX || height > INT_MAX ||
        static_cast<uint64_t>(width) * height > (256ull * 1024ull * 1024ull) / 4ull)
        png_error(png, "PNG dimensions exceed the Proteus image limit");

    if (bit_depth == 16) png_set_strip_16(png);
    if (color_type == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(png);
    if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8) png_set_expand_gray_1_2_4_to_8(png);
    if (png_get_valid(png, info, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(png);
    if (color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA)
        png_set_gray_to_rgb(png);
    if (!(color_type & PNG_COLOR_MASK_ALPHA) && !png_get_valid(png, info, PNG_INFO_tRNS))
        png_set_filler(png, 0xff, PNG_FILLER_AFTER);
    png_set_interlace_handling(png);
    png_read_update_info(png, info);

    const size_t row_bytes = static_cast<size_t>(width) * 4u;
    if (png_get_rowbytes(png, info) != row_bytes)
        png_error(png, "PNG decoder did not produce RGBA rows");
    state->pixels = static_cast<uint8_t*>(std::malloc(row_bytes * height));
    state->rows = static_cast<png_bytep*>(std::malloc(sizeof(png_bytep) * height));
    if (!state->pixels || !state->rows) png_error(png, "out of memory decoding PNG");
    for (png_uint_32 y = 0; y < height; ++y)
        state->rows[y] = state->pixels + static_cast<size_t>(y) * row_bytes;
    png_read_image(png, state->rows);
    png_read_end(png, info);
    std::free(state->rows);
    state->rows = nullptr;
    png_destroy_read_struct(&png, &info, nullptr);
    output->width = static_cast<int>(width);
    output->height = static_cast<int>(height);
    output->rgba = state->pixels;
    std::free(state);
    image_error[0] = '\0';
    return 0;
}

} // namespace

extern "C" const char* proteus_image_error(void) { return image_error; }

extern "C" int proteus_image_load_memory(const void* bytes, size_t size, ProteusImage* output) {
    if (!output || !bytes || size < 8) {
        ::snprintf(image_error, sizeof(image_error), "PNG memory load requires an output, bytes, and a complete signature");
        return 1;
    }
    output->width = output->height = 0;
    output->rgba = nullptr;
    const auto* data = static_cast<const uint8_t*>(bytes);
    if (png_sig_cmp(const_cast<png_bytep>(data), 0, 8) != 0) {
        ::snprintf(image_error, sizeof(image_error), "libpng fallback supports PNG data only");
        return 1;
    }
    return decode_png(data, size, output);
}

extern "C" int proteus_image_load(const char* path, ProteusImage* output) {
    if (!path || !output) {
        ::snprintf(image_error, sizeof(image_error), "PNG file load requires a path and output");
        return 1;
    }
    output->width = output->height = 0;
    output->rgba = nullptr;
    SDL_RWops* stream = SDL_RWFromFile(path, "rb");
    if (!stream) {
        ::snprintf(image_error, sizeof(image_error), "%s", SDL_GetError());
        return 1;
    }
    const Sint64 length = SDL_RWsize(stream);
    if (length < 8 || static_cast<uint64_t>(length) > 256ull * 1024ull * 1024ull) {
        SDL_RWclose(stream);
        ::snprintf(image_error, sizeof(image_error), "PNG file size is invalid or exceeds 256 MiB");
        return 1;
    }
    auto* bytes = static_cast<uint8_t*>(std::malloc(static_cast<size_t>(length)));
    if (!bytes) {
        SDL_RWclose(stream);
        ::snprintf(image_error, sizeof(image_error), "out of memory reading PNG file");
        return 1;
    }
    const size_t read = SDL_RWread(stream, bytes, 1, static_cast<size_t>(length));
    SDL_RWclose(stream);
    if (read != static_cast<size_t>(length)) {
        std::free(bytes);
        ::snprintf(image_error, sizeof(image_error), "failed to read complete PNG file");
        return 1;
    }
    const int result = proteus_image_load_memory(bytes, static_cast<size_t>(length), output);
    std::free(bytes);
    return result;
}

extern "C" void proteus_image_free(ProteusImage* image) {
    if (!image) return;
    std::free(image->rgba);
    image->rgba = nullptr;
    image->width = image->height = 0;
}
