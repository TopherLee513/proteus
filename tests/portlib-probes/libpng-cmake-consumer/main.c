#include <png.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv) {
    if (argc != 2) {
        fputs("usage: proteus-libpng-consumer IMAGE.png\n", stderr);
        return 2;
    }
    FILE* input = fopen(argv[1], "rb");
    if (!input) {
        perror("could not open PNG input");
        return 3;
    }
    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png) {
        fclose(input);
        fputs("could not create libpng reader\n", stderr);
        return 4;
    }
    png_infop info = png_create_info_struct(png);
    if (!info) {
        png_destroy_read_struct(&png, NULL, NULL);
        fclose(input);
        fputs("could not create libpng metadata\n", stderr);
        return 5;
    }
    if (setjmp(png_jmpbuf(png))) {
        png_destroy_read_struct(&png, &info, NULL);
        fclose(input);
        fputs("libpng rejected the image\n", stderr);
        return 6;
    }
    png_init_io(png, input);
    png_read_info(png, info);
    const png_uint_32 width = png_get_image_width(png, info);
    const png_uint_32 height = png_get_image_height(png, info);
    if (width == 0 || height == 0 || width > 8192 || height > 8192) {
        png_destroy_read_struct(&png, &info, NULL);
        fclose(input);
        fputs("decoded PNG dimensions are invalid\n", stderr);
        return 7;
    }
    png_read_update_info(png, info);
    const png_size_t row_bytes = png_get_rowbytes(png, info);
    png_bytep pixels = (png_bytep)malloc(row_bytes * height);
    png_bytep* rows = (png_bytep*)malloc(sizeof(png_bytep) * height);
    if (!pixels || !rows) {
        free(rows);
        free(pixels);
        png_destroy_read_struct(&png, &info, NULL);
        fclose(input);
        fputs("could not allocate decoded PNG rows\n", stderr);
        return 8;
    }
    for (png_uint_32 y = 0; y < height; ++y) rows[y] = pixels + (png_size_t)y * row_bytes;
    png_read_image(png, rows);
    png_read_end(png, info);
    printf("decoded %ux%u PNG (%lu bytes per row) with libpng %s\n",
        (unsigned)width, (unsigned)height, (unsigned long)row_bytes, PNG_LIBPNG_VER_STRING);
    free(rows);
    free(pixels);
    png_destroy_read_struct(&png, &info, NULL);
    fclose(input);
    return 0;
}
