#include <SDL.h>
#include <proteus/sdl2_compat.h>
#include <proteus/image.h>
#include <proteus/mixer.h>
#include <proteus/net.h>
#if PROTEUS_TESTBED_HAS_VIDEO
#include <proteus/video.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Options {
    const char *image;
    const char *sound;
    const char *host;
    const char *video;
    int port;
    int frames;
} Options;

static void usage(const char *program) {
    printf("Usage: %s [--image file] [--sound wav] [--connect host port] [--video file] [--frames count]\n", program);
}

static int parse_options(int argc, char **argv, Options *options) {
    int i;
    options->port = 0;
    options->frames = 0;
    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            usage(argv[0]);
            return 1;
        } else if (strcmp(argv[i], "--image") == 0 && i + 1 < argc) {
            options->image = argv[++i];
        } else if (strcmp(argv[i], "--sound") == 0 && i + 1 < argc) {
            options->sound = argv[++i];
        } else if (strcmp(argv[i], "--connect") == 0 && i + 2 < argc) {
            options->host = argv[++i];
            options->port = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--video") == 0 && i + 1 < argc) {
            options->video = argv[++i];
        } else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
            options->frames = atoi(argv[++i]);
            if (options->frames < 1) return -1;
        } else {
            fprintf(stderr, "Invalid option: %s\n", argv[i]);
            usage(argv[0]);
            return -1;
        }
    }
    return 0;
}

int main(int argc, char **argv) {
    Options options = {0};
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Texture *image_texture = NULL;
    SDL_Event event;
    ProteusImage image = {0, 0, NULL};
    int mixer_open = 0;
    int network_open = 0;
    int failed = 0;
    int running = 1;
    int frame = 0;
    int parsed = parse_options(argc, argv, &options);

    if (parsed > 0) return 0;
    if (parsed < 0) return 2;

    printf("Proteus game testbed features: SDL2 window/input");
#if PROTEUS_TESTBED_HAS_IMAGE
    printf(", SDL2_image");
#endif
#if PROTEUS_TESTBED_HAS_MIXER
    printf(", SDL2_mixer");
#endif
#if PROTEUS_TESTBED_HAS_NET
    printf(", SDL2_net");
#endif
#if PROTEUS_TESTBED_HAS_VIDEO
    printf(", FFmpeg video");
#endif
    putchar('\n');

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "Window/input initialization failed: %s\n", SDL_GetError());
        return 1;
    }
    window = SDL_CreateWindow("Proteus Engine Game Testbed",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 480,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_SHOWN);
    if (!window) {
        fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    renderer = SDL_CreateRenderer(window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);

    if (options.image) {
#if PROTEUS_TESTBED_HAS_IMAGE
        if (proteus_image_load(options.image, &image) != 0) {
            fprintf(stderr, "Image load failed: %s\n", proteus_image_error());
            failed = 1;
        } else {
            printf("Image loaded: %dx%d RGBA\n", image.width, image.height);
            if (renderer) {
                image_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                    SDL_TEXTUREACCESS_STATIC, image.width, image.height);
                if (!image_texture || SDL_UpdateTexture(image_texture, NULL, image.rgba,
                    image.width * 4) != 0) {
                    fprintf(stderr, "Image texture upload failed: %s\n", SDL_GetError());
                    failed = 1;
                }
            }
        }
#else
        fprintf(stderr, "Image test requested, but this Proteus Engine build has no SDL2_image target\n");
        failed = 1;
#endif
    }

    if (options.sound) {
#if PROTEUS_TESTBED_HAS_MIXER
        if (proteus_mixer_open(44100, 2, 2048) != 0) {
            fprintf(stderr, "Audio open failed: %s\n", proteus_mixer_error());
            failed = 1;
        } else {
            mixer_open = 1;
            if (proteus_mixer_play(options.sound) != 0) {
                fprintf(stderr, "Sound playback failed: %s\n", proteus_mixer_error());
                failed = 1;
            } else {
                printf("Sound playback started: %s\n", options.sound);
            }
        }
#else
        fprintf(stderr, "Sound test requested, but this Proteus Engine build has no SDL2_mixer target\n");
        failed = 1;
#endif
    }

    if (options.host) {
#if PROTEUS_TESTBED_HAS_NET
        if (proteus_net_init() != 0) {
            fprintf(stderr, "Network initialization failed: %s\n", proteus_net_error());
            failed = 1;
        } else {
            network_open = 1;
            if (proteus_net_connect(options.host, options.port) != 0) {
                fprintf(stderr, "TCP connection failed: %s\n", proteus_net_error());
                failed = 1;
            } else {
                printf("TCP connection succeeded: %s:%d\n", options.host, options.port);
            }
        }
#else
        fprintf(stderr, "Network test requested, but this Proteus Engine build has no SDL2_net target\n");
        failed = 1;
#endif
    }

    if (options.video) {
#if PROTEUS_TESTBED_HAS_VIDEO
        if (!renderer) {
            fprintf(stderr, "Video playback requires an SDL_Renderer\n");
            failed = 1;
        } else if (proteus_video_play(options.video, renderer) != 0) {
            fprintf(stderr, "Video playback failed: %s\n", proteus_video_error());
            failed = 1;
        }
#else
        fprintf(stderr, "Video test requested, but FFmpeg video support is not enabled for this build\n");
        failed = 1;
#endif
    }

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT ||
                (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE))
                running = 0;
        }
        if (renderer) {
            SDL_SetRenderDrawColor(renderer, 24, 32, 48, 255);
            SDL_RenderClear(renderer);
            if (image_texture) {
                SDL_Rect destination = {0, 0, image.width, image.height};
                SDL_RenderCopy(renderer, image_texture, NULL, &destination);
            }
            SDL_RenderPresent(renderer);
        }
        ++frame;
        if (options.frames && frame >= options.frames) running = 0;
        SDL_Delay(16);
    }

    if (image_texture) SDL_DestroyTexture(image_texture);
#if PROTEUS_TESTBED_HAS_IMAGE
    proteus_image_free(&image);
#endif
#if PROTEUS_TESTBED_HAS_MIXER
    if (mixer_open) proteus_mixer_close();
#endif
#if PROTEUS_TESTBED_HAS_NET
    if (network_open) proteus_net_quit();
#endif
    if (renderer) SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return failed ? 1 : 0;
}
