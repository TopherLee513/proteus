#include <SDL.h>
#include <proteus/gfx.h>

#include <stdio.h>
#include <string.h>

typedef struct TestOptions {
    int require_window;
    int require_renderer;
    int require_audio;
} TestOptions;

typedef struct TestResults {
    int passed;
    int skipped;
    int failed;
} TestResults;

static void report(TestResults *results, const char *name, const char *state,
                   const char *detail) {
    printf("%s: %s", state, name);
    if (detail && detail[0]) printf(" (%s)", detail);
    putchar('\n');
    if (strcmp(state, "PASS") == 0) ++results->passed;
    else if (strcmp(state, "SKIP") == 0) ++results->skipped;
    else ++results->failed;
}

static int test_version(TestResults *results) {
    SDL_version compiled;
    SDL_version linked;
    SDL_VERSION(&compiled);
    SDL_GetVersion(&linked);
    printf("SDL2 headers=%u.%u.%u runtime=%u.%u.%u\n",
           compiled.major, compiled.minor, compiled.patch,
           linked.major, linked.minor, linked.patch);
    if (compiled.major != 2 || linked.major != 2) {
        report(results, "SDL2 major version", "FAIL", "expected SDL2");
        return 0;
    }
    report(results, "SDL2 major version", "PASS", NULL);
    return 1;
}

static int test_timer_events(TestResults *results) {
    Uint32 before;
    Uint32 after;
    SDL_Event pushed;
    SDL_Event received;
    int found = 0;

    if (SDL_Init(SDL_INIT_TIMER | SDL_INIT_EVENTS) != 0) {
        report(results, "timer and events init", "FAIL", SDL_GetError());
        return 0;
    }
    report(results, "timer and events init", "PASS", NULL);

    before = SDL_GetTicks();
    SDL_Delay(20);
    after = SDL_GetTicks();
    if ((Uint32)(after - before) == 0)
        report(results, "timer delay", "FAIL", "ticks did not advance after SDL_Delay");
    else report(results, "timer delay", "PASS", NULL);

    SDL_memset(&pushed, 0, sizeof(pushed));
    pushed.type = SDL_USEREVENT;
    pushed.user.code = 0x5052;
    if (SDL_PushEvent(&pushed) < 0) {
        report(results, "event queue round trip", "FAIL", SDL_GetError());
    } else {
        while (SDL_PollEvent(&received)) {
            if (received.type == SDL_USEREVENT && received.user.code == 0x5052) {
                found = 1;
                break;
            }
        }
        report(results, "event queue round trip", found ? "PASS" : "FAIL",
               found ? NULL : "pushed event was not received");
    }
    SDL_Quit();
    return results->failed == 0;
}

static void test_audio(TestResults *results, const TestOptions *options) {
    SDL_AudioSpec desired;
    SDL_AudioDeviceID device;
    Sint16 samples[2048];
    int i;
    if (SDL_Init(0) != 0) {
        report(results, "SDL base init for audio", "FAIL", SDL_GetError());
        return;
    }
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        report(results, "audio subsystem", options->require_audio ? "FAIL" : "SKIP", SDL_GetError());
        SDL_Quit();
        return;
    }
    report(results, "audio subsystem", "PASS", NULL);
    SDL_zero(desired);
    desired.freq = 22050;
    desired.format = AUDIO_S16SYS;
    desired.channels = 1;
    desired.samples = 512;
    device = SDL_OpenAudioDevice(NULL, 0, &desired, NULL, 0);
    if (!device) {
        report(results, "audio device and PCM queue", options->require_audio ? "FAIL" : "SKIP",
               SDL_GetError());
    } else {
        for (i = 0; i < (int)(sizeof(samples) / sizeof(samples[0])); ++i)
            samples[i] = ((i / 50) & 1) ? 7000 : -7000;
        if (SDL_QueueAudio(device, samples, (Uint32)sizeof(samples)) != 0) {
            report(results, "audio device and PCM queue", "FAIL", SDL_GetError());
        } else {
            SDL_PauseAudioDevice(device, 0);
            SDL_Delay(20);
            report(results, "audio device and PCM queue", "PASS",
                   "PCM accepted and queued; audible output is not measured");
        }
        SDL_ClearQueuedAudio(device);
        SDL_CloseAudioDevice(device);
    }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    SDL_Quit();
}

static void test_joystick(TestResults *results) {
    int count;
    SDL_Joystick *joystick;
    if (SDL_Init(0) != 0) {
        report(results, "SDL base init for joystick", "FAIL", SDL_GetError());
        return;
    }
    if (SDL_InitSubSystem(SDL_INIT_JOYSTICK) != 0) {
        report(results, "joystick subsystem", "SKIP", SDL_GetError());
        SDL_Quit();
        return;
    }
    report(results, "joystick subsystem", "PASS", NULL);
    count = SDL_NumJoysticks();
    if (count <= 0) {
        report(results, "joystick enumerate and poll", "SKIP",
               count < 0 ? SDL_GetError() : "no controller connected");
    } else {
        joystick = SDL_JoystickOpen(0);
        if (!joystick) {
            report(results, "joystick enumerate and poll", "FAIL", SDL_GetError());
        } else {
            SDL_JoystickUpdate();
            (void)SDL_JoystickGetAxis(joystick, 0);
            (void)SDL_JoystickGetButton(joystick, 0);
            /* Zero-duration/zero-amplitude request is a no-op if supported;
             * the call keeps rumble in the target link surface. */
            (void)SDL_JoystickRumble(joystick, 0, 0, 0);
            report(results, "joystick enumerate and poll", "PASS", NULL);
            SDL_JoystickClose(joystick);
        }
    }
    SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
    SDL_Quit();
}

static ProteusGfxResult load_embedded_bmp_texture(
    ProteusGfxDevice *device, void **texture_out) {
    static const Uint8 bmp[70] = {
        'B', 'M', 70, 0, 0, 0, 0, 0, 0, 0, 54, 0, 0, 0,
        40, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 1, 0, 24, 0,
        0, 0, 0, 0, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0,
        /* Bottom row: blue, white, then two bytes of row padding. */
        255, 0, 0, 255, 255, 255, 0, 0,
        /* Top row: red, green, then two bytes of row padding. */
        0, 0, 255, 0, 255, 0, 0, 0
    };
    SDL_RWops *rw = SDL_RWFromConstMem(bmp, (int)sizeof(bmp));
    SDL_Surface *decoded;
    SDL_Surface *rgba;
    ProteusGfxResult result;
    if (!rw) return PROTEUS_GFX_RESOURCE_ERROR;
    decoded = SDL_LoadBMP_RW(rw, 1);
    if (!decoded) return PROTEUS_GFX_RESOURCE_ERROR;
    rgba = SDL_ConvertSurfaceFormat(decoded, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(decoded);
    if (!rgba) return PROTEUS_GFX_RESOURCE_ERROR;
    if (SDL_MUSTLOCK(rgba) && SDL_LockSurface(rgba) != 0) {
        SDL_FreeSurface(rgba);
        return PROTEUS_GFX_RESOURCE_ERROR;
    }
    result = proteus_gfx_texture_create_rgba8(device,
        (const uint8_t *)rgba->pixels, (uint32_t)rgba->w, (uint32_t)rgba->h,
        (uint32_t)rgba->pitch, texture_out);
    if (SDL_MUSTLOCK(rgba)) SDL_UnlockSurface(rgba);
    SDL_FreeSurface(rgba);
    return result;
}

static int test_window(TestResults *results, const TestOptions *options) {
    SDL_Window *window;
    SDL_Renderer *renderer;
    int video_initialized = 0;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        const char *state = options->require_window ? "FAIL" : "SKIP";
        report(results, "video subsystem", state, SDL_GetError());
        return !options->require_window;
    }
    video_initialized = 1;
    report(results, "video subsystem", "PASS", NULL);

    window = SDL_CreateWindow("Proteus SDL2 portlib check",
        SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 320, 200,
        SDL_WINDOW_HIDDEN);
    if (!window) {
        const char *state = options->require_window ? "FAIL" : "SKIP";
        report(results, "window creation", state, SDL_GetError());
        if (video_initialized) SDL_Quit();
        return !options->require_window;
    }
    report(results, "window creation", "PASS", NULL);

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (!renderer) {
        const char *state = options->require_renderer ? "FAIL" : "SKIP";
        report(results, "software renderer", state, SDL_GetError());
    } else {
        if (SDL_SetRenderDrawColor(renderer, 32, 80, 128, 255) != 0 ||
            SDL_RenderClear(renderer) != 0) {
            report(results, "renderer clear", "FAIL", SDL_GetError());
        } else {
            SDL_RenderPresent(renderer);
            report(results, "renderer clear", "PASS", NULL);
        }
#if SDL_VERSION_ATLEAST(2, 0, 18)
        {
            const ProteusGfxVertex2D vertices[3] = {
                {48.0f, 48.0f, 0.0f, 0.0f, {255, 64, 64, 255}},
                {272.0f, 48.0f, 1.0f, 0.0f, {64, 255, 64, 255}},
                {160.0f, 176.0f, 0.5f, 1.0f, {64, 64, 255, 255}}
            };
            const uint32_t indices[3] = {0, 1, 2};
            const uint8_t pixels[16] = {
                255, 32, 32, 255, 32, 255, 32, 255,
                32, 32, 255, 255, 255, 255, 255, 255
            };
            ProteusGfxDevice *device = NULL;
            ProteusGfxMesh *mesh = NULL;
            void *texture = NULL;
            void *bmp_texture = NULL;
            ProteusGfxCapabilitiesV1 capabilities = {0};
            ProteusGfxResult result = proteus_gfx_create_sdl2(renderer, &device);
            if (result == PROTEUS_GFX_OK) {
                capabilities.struct_size = sizeof(capabilities);
                result = proteus_gfx_get_capabilities_v1(device, &capabilities);
            }
            if (result == PROTEUS_GFX_OK &&
                (capabilities.supported & (PROTEUS_GFX_CAP_COLORED_TRIANGLES_2D |
                                           PROTEUS_GFX_CAP_TEXTURED_TRIANGLES_2D)) ==
                    (PROTEUS_GFX_CAP_COLORED_TRIANGLES_2D |
                     PROTEUS_GFX_CAP_TEXTURED_TRIANGLES_2D)) {
                result = proteus_gfx_draw_triangles_2d(device, NULL, vertices, 3, indices, 3);
                if (result == PROTEUS_GFX_OK)
                    result = proteus_gfx_texture_create_rgba8(device, pixels, 2, 2, 8, &texture);
                if (result == PROTEUS_GFX_OK)
                    result = proteus_gfx_texture_update_rgba8(device, texture, pixels, 2, 2, 8);
                if (result == PROTEUS_GFX_OK)
                    result = load_embedded_bmp_texture(device, &bmp_texture);
                if (result == PROTEUS_GFX_OK)
                    result = proteus_gfx_draw_triangles_2d(device, texture, vertices, 3, indices, 3);
                if (result == PROTEUS_GFX_OK)
                    result = proteus_gfx_mesh_create_2d(device, vertices, 3, indices, 3, &mesh);
                if (result == PROTEUS_GFX_OK)
                    result = proteus_gfx_draw_mesh_2d(device, mesh, bmp_texture);
                if (result == PROTEUS_GFX_OK)
                    result = proteus_gfx_present(device);
                if (result == PROTEUS_GFX_OK)
                    report(results, "Proteus C facade BMP decode, texture update and geometry", "PASS", NULL);
                else
                    report(results, "Proteus C facade BMP decode, texture update and geometry", "FAIL", SDL_GetError());
            } else {
                report(results, "Proteus C facade BMP decode, texture update and geometry", "FAIL",
                       result == PROTEUS_GFX_OK ? "colored or textured 2D capability missing" : SDL_GetError());
            }
            proteus_gfx_mesh_destroy(device, mesh);
            proteus_gfx_texture_destroy(device, texture);
            proteus_gfx_texture_destroy(device, bmp_texture);
            proteus_gfx_destroy(device);
        }
#else
        report(results, "Proteus C facade BMP decode, texture update and geometry", "SKIP",
               "SDL_RenderGeometry requires SDL 2.0.18 or newer");
#endif
        SDL_DestroyRenderer(renderer);
    }
    SDL_DestroyWindow(window);
    SDL_Quit();
    return results->failed == 0;
}

static void print_usage(const char *program) {
    printf("Usage: %s [--require-window] [--require-renderer] [--require-audio]\n"
           "Checks SDL2 version, timer, events, audio, and window/render support.\n"
           "Optional platform features skip when unavailable unless required.\n", program);
}

int main(int argc, char **argv) {
    TestOptions options = {0, 0, 0};
    TestResults results = {0, 0, 0};
    int i;

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--require-window") == 0) options.require_window = 1;
        else if (strcmp(argv[i], "--require-renderer") == 0) {
            options.require_renderer = 1;
            options.require_window = 1;
        } else if (strcmp(argv[i], "--require-audio") == 0) {
            options.require_audio = 1;
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 2;
        }
    }

    test_version(&results);
    test_timer_events(&results);
    test_audio(&results, &options);
    test_joystick(&results);
    test_window(&results, &options);
    printf("SDL2 portlib checks: %d passed, %d skipped, %d failed\n",
           results.passed, results.skipped, results.failed);
    return results.failed == 0 ? 0 : 1;
}
