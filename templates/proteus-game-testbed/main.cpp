#include <SDL.h>
#include <proteus/core.h>
#include <proteus/sdl2.h>
#include <proteus/sdl2_compat.h>
#include <proteus/image.h>
#include <proteus/mixer.h>
#include <proteus/net.h>
#if PROTEUS_TESTBED_HAS_TTF
#include <proteus/ttf.h>
#endif
#if PROTEUS_TESTBED_HAS_VIDEO
#include <proteus/video.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <algorithm>

typedef struct Options {
    const char *image;
    const char *sound;
    const char *font;
    const char *host;
    const char *video;
    const char *json;
    const char *gltf;
    int require_input;
    int sample;
    int port;
    int frames;
} Options;

static void usage(const char *program) {
    printf("Usage: %s [--sample] [--image png] [--sound wav|mp3] [--font ttf] [--json file] [--gltf file] [--connect host port] [--video file] [--frames count] [--require-input]\n", program);
}

static std::string sample_asset(const char *name) {
#ifdef PROTEUS_TESTBED_ASSET_DIR
    return std::string(PROTEUS_TESTBED_ASSET_DIR) + "/" + name;
#else
    char *base = SDL_GetBasePath();
    std::string path = base ? base : "";
    if (base) SDL_free(base);
    return path + "assets/" + name;
#endif
}

static int parse_options(int argc, char **argv, Options *options) {
    int i;
    options->port = 0;
    options->frames = 0;
    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            usage(argv[0]);
            return 1;
        } else if (strcmp(argv[i], "--sample") == 0) {
            options->sample = 1;
        } else if (strcmp(argv[i], "--image") == 0 && i + 1 < argc) {
            options->image = argv[++i];
        } else if (strcmp(argv[i], "--sound") == 0 && i + 1 < argc) {
            options->sound = argv[++i];
        } else if (strcmp(argv[i], "--font") == 0 && i + 1 < argc) {
            options->font = argv[++i];
        } else if (strcmp(argv[i], "--connect") == 0 && i + 2 < argc) {
            options->host = argv[++i];
            options->port = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--video") == 0 && i + 1 < argc) {
            options->video = argv[++i];
        } else if (strcmp(argv[i], "--json") == 0 && i + 1 < argc) {
            options->json = argv[++i];
        } else if (strcmp(argv[i], "--gltf") == 0 && i + 1 < argc) {
            options->gltf = argv[++i];
        } else if (strcmp(argv[i], "--require-input") == 0) {
            options->require_input = 1;
        } else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
            options->frames = atoi(argv[++i]);
            if (options->frames < 1) return -1;
        } else {
            fprintf(stderr, "Invalid option: %s\n", argv[i]);
            usage(argv[0]);
            return -1;
        }
    }
    if (options->require_input && !options->frames) {
        fprintf(stderr, "--require-input needs a finite --frames count\n");
        return -1;
    }
    return 0;
}

#if PROTEUS_TESTBED_HAS_JSON
int proteus_testbed_json(const char *path);
#endif
#if PROTEUS_TESTBED_HAS_GLTF
int proteus_testbed_gltf(const char *path);
#endif

int main(int argc, char **argv) {
    printf("Proteus Engine %s\n", proteus_version());
    Options options{};
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    SDL_Texture *image_texture = nullptr;
    SDL_Texture *font_texture = nullptr;
    SDL_Event event;
    SDL_Joystick *joystick = nullptr;
    int observed_input = 0;
    ProteusImage image{0, 0, nullptr};
    ProteusImage rendered_text{0, 0, nullptr};
    int mixer_open = 0;
    SDL_AudioDeviceID audio_device = 0;
    SDL_AudioSpec wav_spec{};
    Uint8 *wav_buffer = nullptr;
    Uint32 wav_length = 0;
    int ttf_open = 0;
    int network_open = 0;
    int failed = 0;
    int running = 1;
    int frame = 0;
    std::string default_image_path, default_sound_path, default_font_path;
    std::string default_json_path, default_gltf_path;
    int parsed = parse_options(argc, argv, &options);

    if (parsed > 0) return 0;
    if (parsed < 0) return 2;

    printf("Proteus game testbed features: SDL2 window/input");
#if PROTEUS_TESTBED_HAS_IMAGE
    printf(", SDL2_image");
#endif
#if PROTEUS_TESTBED_HAS_MIXER
    printf(", SDL2_mixer/WAV audio");
#else
    printf(", SDL2 WAV audio");
#endif
#if PROTEUS_TESTBED_HAS_TTF
    printf(", SDL2_ttf");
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
    if (argc <= 1 || options.sample) {
#if PROTEUS_TESTBED_HAS_IMAGE
        default_image_path = sample_asset("mascot.png");
        options.image = default_image_path.c_str();
#endif
        default_sound_path = sample_asset("sound.wav");
        options.sound = default_sound_path.c_str();
#if PROTEUS_TESTBED_HAS_JSON
        default_json_path = sample_asset("config.json");
        options.json = default_json_path.c_str();
#endif
#if PROTEUS_TESTBED_HAS_GLTF
        default_gltf_path = sample_asset("model.gltf");
        options.gltf = default_gltf_path.c_str();
#endif
#if PROTEUS_TESTBED_HAS_TTF
        default_font_path = sample_asset("DejaVuSans.ttf");
        options.font = default_font_path.c_str();
#endif
    }
    window = SDL_CreateWindow("Proteus Engine Game Testbed",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 480,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_SHOWN);
    if (!window) {
        fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    renderer = static_cast<SDL_Renderer *>(proteus_sdl2_create_renderer(window));
    if (!renderer) {
        fprintf(stderr, "Renderer creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_RendererInfo renderer_info{};
    if (SDL_GetRendererInfo(renderer, &renderer_info) == 0)
        printf("Renderer: %s (%s)\n", renderer_info.name,
               renderer_info.flags & SDL_RENDERER_ACCELERATED ? "reports acceleration" : "software or unreported acceleration");
    printf("Platform: %s | Proteus Engine: %s\n", SDL_GetPlatform(), proteus_version());
    if (SDL_InitSubSystem(SDL_INIT_JOYSTICK) == 0) {
        if (SDL_NumJoysticks() > 0) joystick = SDL_JoystickOpen(0);
    } else {
        fprintf(stderr, "Joystick subsystem unavailable: %s\n", SDL_GetError());
    }
    if (options.json) {
#if PROTEUS_TESTBED_HAS_JSON
        failed |= proteus_testbed_json(options.json);
#else
        fprintf(stderr, "JSON probe requires a jsoncpp target source checkout\n");
        failed = 1;
#endif
    }
    if (options.gltf) {
#if PROTEUS_TESTBED_HAS_GLTF
        failed |= proteus_testbed_gltf(options.gltf);
#else
        fprintf(stderr, "glTF probe requires PROTEUS_TESTBED_CGLTF_INCLUDE\n");
        failed = 1;
#endif
    }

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
                if (!image_texture || SDL_UpdateTexture(image_texture, nullptr, image.rgba,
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

    if (options.font) {
#if PROTEUS_TESTBED_HAS_TTF
        char label[256];
        snprintf(label, sizeof(label), "Proteus Engine %s | %s | %s",
                 proteus_version(), SDL_GetPlatform(),
                 renderer_info.name ? renderer_info.name : "SDL2 renderer");
        if (proteus_ttf_open(options.font, 18) != 0) {
            fprintf(stderr, "Font open failed: %s\n", proteus_ttf_error());
            failed = 1;
        } else {
            ttf_open = 1;
            if (proteus_ttf_render(label, &rendered_text) != 0) {
                fprintf(stderr, "Font rendering failed: %s\n", proteus_ttf_error());
                failed = 1;
            } else if (renderer) {
                font_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                    SDL_TEXTUREACCESS_STATIC, rendered_text.width, rendered_text.height);
                if (!font_texture || SDL_UpdateTexture(font_texture, nullptr, rendered_text.rgba,
                    rendered_text.width * 4) != 0) {
                    fprintf(stderr, "Font texture upload failed: %s\n", SDL_GetError());
                    failed = 1;
                } else {
                    printf("Font rendered: %dx%d (%s)\n", rendered_text.width,
                           rendered_text.height, options.font);
                }
            }
        }
#else
        fprintf(stderr, "Font test requested, but this Engine build has no SDL2_ttf target\n");
        failed = 1;
#endif
    }

    if (options.sound) {
        int sound_started = 0;
#if PROTEUS_TESTBED_HAS_MIXER
        if (proteus_mixer_open(44100, 2, 2048) != 0) {
            fprintf(stderr, "SDL2_mixer unavailable; trying SDL2 WAV playback: %s\n", proteus_mixer_error());
        } else {
            mixer_open = 1;
            const char *extension = strrchr(options.sound, '.');
            int result = extension && SDL_strcasecmp(extension, ".mp3") == 0
                ? proteus_mixer_play_mp3(options.sound) : proteus_mixer_play(options.sound);
            if (result != 0) {
                fprintf(stderr, "Sound playback failed: %s\n", proteus_mixer_error());
            } else {
                sound_started = 1;
                printf("Sound playback started: %s\n", options.sound);
            }
        }
#endif
        if (!sound_started) {
            const char *extension = strrchr(options.sound, '.');
            if (extension && SDL_strcasecmp(extension, ".mp3") == 0) {
                fprintf(stderr, "MP3 playback requires SDL2_mixer with an MP3 decoder\n");
                failed = 1;
            } else if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0 ||
                       !SDL_LoadWAV(options.sound, &wav_spec, &wav_buffer, &wav_length)) {
                fprintf(stderr, "WAV load/audio initialization failed: %s\n", SDL_GetError());
                failed = 1;
            } else {
                audio_device = SDL_OpenAudioDevice(nullptr, 0, &wav_spec, nullptr, 0);
                if (!audio_device || SDL_QueueAudio(audio_device, wav_buffer, wav_length) != 0) {
                    fprintf(stderr, "WAV playback failed: %s\n", SDL_GetError());
                    failed = 1;
                } else {
                    SDL_PauseAudioDevice(audio_device, 0);
                    printf("WAV playback started through SDL2: %s\n", options.sound);
                }
                SDL_FreeWAV(wav_buffer);
                wav_buffer = nullptr;
            }
        }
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
            if (event.type == SDL_JOYDEVICEADDED && !joystick)
                joystick = SDL_JoystickOpen(event.jdevice.which);
            if (event.type == SDL_JOYDEVICEREMOVED && joystick &&
                SDL_JoystickInstanceID(joystick) == event.jdevice.which) {
                SDL_JoystickClose(joystick);
                joystick = nullptr;
            }
            if (!observed_input && (event.type == SDL_KEYDOWN || event.type == SDL_MOUSEBUTTONDOWN ||
                event.type == SDL_FINGERDOWN || event.type == SDL_JOYBUTTONDOWN ||
                (event.type == SDL_JOYAXISMOTION && (event.jaxis.value > 16000 || event.jaxis.value < -16000)))) {
                observed_input = 1;
                printf("Input event observed: %u\n", (unsigned)event.type);
            }
        }
        if (renderer) {
            if (SDL_SetRenderDrawColor(renderer, 24, observed_input ? 80 : 32, 48, 255) < 0 ||
                SDL_RenderClear(renderer) < 0) {
                fprintf(stderr, "Frame rendering failed: %s\n", SDL_GetError());
                failed = 1;
                break;
            }
            if (image_texture) {
                const float scale = std::min(256.0f / image.width, 256.0f / image.height);
                SDL_Rect destination{24, 24, static_cast<int>(image.width * scale),
                                     static_cast<int>(image.height * scale)};
                if (SDL_RenderCopy(renderer, image_texture, nullptr, &destination) < 0) {
                    fprintf(stderr, "Image drawing failed: %s\n", SDL_GetError());
                    failed = 1;
                    break;
                }
            }
            if (font_texture) {
                SDL_Rect destination{24, 310, rendered_text.width, rendered_text.height};
                if (SDL_RenderCopy(renderer, font_texture, nullptr, &destination) < 0) {
                    fprintf(stderr, "Font rendering to window failed: %s\n", SDL_GetError());
                    failed = 1;
                    break;
                }
            }
            SDL_RenderPresent(renderer);
        }
        ++frame;
        if (options.frames && frame >= options.frames) running = 0;
        SDL_Delay(16);
    }

    if (options.require_input && !observed_input) {
        fprintf(stderr, "No input event observed\n");
        failed = 1;
    }
    if (joystick) SDL_JoystickClose(joystick);

    if (image_texture) SDL_DestroyTexture(image_texture);
    if (font_texture) SDL_DestroyTexture(font_texture);
#if PROTEUS_TESTBED_HAS_IMAGE
    proteus_image_free(&image);
#endif
#if PROTEUS_TESTBED_HAS_TTF
    if (ttf_open) proteus_ttf_close();
    proteus_image_free(&rendered_text);
#endif
    if (wav_buffer) SDL_FreeWAV(wav_buffer);
    if (audio_device) SDL_CloseAudioDevice(audio_device);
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
