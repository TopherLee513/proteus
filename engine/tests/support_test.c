#include <proteus/sdl2.h>
#include <proteus/raylib_sdl2.h>
#include <stdio.h>
#include <string.h>
#if PROTEUS_HAS_IMAGE
#include <proteus/image.h>
#include <SDL.h>
#endif
#if PROTEUS_HAS_MIXER
#include <proteus/mixer.h>
#endif
#if PROTEUS_HAS_TTF
#include <proteus/ttf.h>
#endif
#if PROTEUS_HAS_NET
#include <proteus/net.h>
#endif
#if PROTEUS_HAS_RAYLIB
#include <proteus/raylib.h>
#endif

static int fails;
static void expect(int ok, const char *message) {
    if (!ok) { fprintf(stderr, "%s\n", message); ++fails; }
}

int main(void) {
    ProteusRaylibSdl2 platform;
#if PROTEUS_HAS_IMAGE
    ProteusImage image;
    SDL_Surface *surface;
    const char *bmp = "/tmp/proteus-engine-pixel.bmp";
#endif
#if PROTEUS_HAS_TTF
    ProteusImage glyph;
    int measured_width = 0, measured_height = 0;
    const char *font = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
#endif
    expect(proteus_sdl2_init() == 0, proteus_sdl2_error());
    expect(proteus_raylib_sdl2_open(&platform, 32, 32, "proteus-raylib-sdl2") == 0, proteus_raylib_sdl2_error());
    expect(proteus_raylib_sdl2_show(&platform) == 0, "show SDL software window");
    expect(proteus_raylib_sdl2_clear(&platform, 0, 0, 0, 255) == 0, "clear SDL software renderer");
    expect(proteus_raylib_sdl2_fill_rect(&platform, 2, 2, 12, 9, 255, 32, 64, 255) == 0, "fill SDL rectangle");
    expect(proteus_raylib_sdl2_fill_rect(&platform, 0, 0, 0, 12, 255, 0, 0, 255) != 0, "reject empty rectangle");
    proteus_raylib_sdl2_poll(&platform);
    proteus_raylib_sdl2_present(&platform);
    expect(platform.should_close == 0, "platform closed during probe");
    proteus_raylib_sdl2_close(&platform);
#if PROTEUS_HAS_IMAGE
    surface = SDL_CreateRGBSurfaceWithFormat(0, 2, 2, 32, SDL_PIXELFORMAT_RGBA32);
    expect(surface && SDL_SaveBMP(surface, bmp) == 0, "could not write probe bitmap");
    if (surface) SDL_FreeSurface(surface);
    expect(proteus_image_load(bmp, &image) == 0, proteus_image_error());
    expect(image.width == 2 && image.height == 2 && image.rgba, "image size");
    proteus_image_free(&image);
#endif
#if PROTEUS_HAS_MIXER
    expect(proteus_mixer_open(22050, 2, 512) == 0, proteus_mixer_error());
    proteus_mixer_close();
#endif
#if PROTEUS_HAS_TTF
    {
        FILE *font_file = fopen(font, "rb");
        if (!font_file) printf("ttf raster skipped, font missing\n");
        else {
            fclose(font_file);
            expect(proteus_ttf_open(font, 16) == 0, proteus_ttf_error());
            expect(proteus_ttf_measure("Proteus", &measured_width, &measured_height) == 0,
                   proteus_ttf_error());
            expect(measured_width > 0 && measured_height > 0, "UTF-8 font measurement");
            expect(proteus_ttf_render("Proteus", &glyph) == 0, proteus_ttf_error());
            expect(glyph.width > 0 && glyph.rgba, "glyph raster");
            proteus_image_free(&glyph);
            expect(proteus_ttf_render_wrapped(
                "A longer label that should wrap to multiple lines", 92, &glyph) == 0,
                proteus_ttf_error());
            expect(glyph.width <= 92 && glyph.height > 16 && glyph.rgba,
                   "wrapped font renderer did not constrain width and increase line height");
            proteus_image_free(&glyph);
            proteus_ttf_close();
        }
    }
#endif
#if PROTEUS_HAS_NET
    expect(proteus_net_init() == 0, proteus_net_error());
    proteus_net_quit();
#endif
#if PROTEUS_HAS_RAYLIB
    expect(proteus_raylib_version() && strcmp(proteus_raylib_version(), "5.5") == 0, "fetched raylib 5.5");
    printf("raylib %s\n", proteus_raylib_version());
#endif
    proteus_sdl2_shutdown();
    printf("proteus engine support probe %s\n", fails ? "failed" : "ok");
    return fails ? 1 : 0;
}
