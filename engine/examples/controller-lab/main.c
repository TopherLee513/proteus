#include <proteus/sdl2.h>
#include <SDL.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_duration(const char *text, uint32_t *duration) {
    char *end = NULL;
    unsigned long value;
    errno = 0;
    value = strtoul(text, &end, 10);
    if (errno || !text[0] || !end || *end || value > UINT32_MAX) return 0;
    *duration = (uint32_t)value;
    return 1;
}

static void print_devices(const ProteusInputDeviceRegistry *registry) {
    uint32_t i;
    for (i = 0; i < proteus_input_device_registry_count(registry); ++i) {
        ProteusInputDeviceInfo info;
        memset(&info, 0, sizeof(info));
        info.struct_size = sizeof(info);
        if (proteus_input_device_registry_get(registry, i, &info) != PROTEUS_INPUT_DEVICE_OK)
            continue;
        printf("device id=%" PRId64 " type=%u player=", info.device_id, info.device_type);
        if (info.player_index == PROTEUS_INPUT_PLAYER_UNASSIGNED) printf("unassigned");
        else printf("%u", info.player_index);
        printf(" capabilities=0x%" PRIx64 "\n", info.capabilities);
    }
}

int main(int argc, char **argv) {
    uint32_t duration_ms = 15000;
    const char *mapping_path = NULL;
    ProteusInputDeviceRegistry *registry;
    uint32_t started;
    int i;
    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--mapping") == 0 && i + 1 < argc) mapping_path = argv[++i];
        else if (strcmp(argv[i], "--duration-ms") == 0 && i + 1 < argc) {
            if (!parse_duration(argv[++i], &duration_ms)) {
                fprintf(stderr, "invalid --duration-ms value\n");
                return 2;
            }
        } else {
            fprintf(stderr, "usage: %s [--mapping FILE] [--duration-ms N] (0 runs until quit)\n", argv[0]);
            return 2;
        }
    }
    if (proteus_sdl2_init() != 0) {
        fprintf(stderr, "SDL initialization failed: %s\n", proteus_sdl2_error());
        return 1;
    }
    if (mapping_path && proteus_sdl2_load_controller_mappings(mapping_path) < 0) {
        fprintf(stderr, "mapping load failed: %s\n", SDL_GetError());
        proteus_sdl2_shutdown();
        return 1;
    }
    registry = proteus_input_device_registry_create();
    if (!registry) {
        fprintf(stderr, "could not create input device registry\n");
        proteus_sdl2_shutdown();
        return 1;
    }
    {
        int device_index;
        const int device_count = SDL_NumJoysticks();
        for (device_index = 0; device_index < device_count; ++device_index) {
            SDL_Event added;
            memset(&added, 0, sizeof(added));
            added.type = SDL_CONTROLLERDEVICEADDED;
            added.cdevice.type = SDL_CONTROLLERDEVICEADDED;
            added.cdevice.which = device_index;
            if (proteus_sdl2_update_device_registry(registry, &added) != PROTEUS_INPUT_DEVICE_OK)
                fprintf(stderr, "could not inspect startup device index %d: %s\n",
                    device_index, proteus_sdl2_error());
        }
    }
    puts("Controller Lab: connect a mapped controller; Ctrl+C or window quit exits.");
    print_devices(registry);
    started = SDL_GetTicks();
    while (duration_ms == 0 || (uint32_t)(SDL_GetTicks() - started) < duration_ms) {
        ProteusInputEvent event;
        ProteusInputDeviceResult registry_result;
        int polled;
        do {
            polled = proteus_sdl2_poll_event_with_registry(registry, &event, &registry_result);
            if (registry_result != PROTEUS_INPUT_DEVICE_OK)
                fprintf(stderr, "device registry update failed (%d): %s\n", registry_result, proteus_sdl2_error());
            if (polled == 1) {
                if (event.type == PROTEUS_INPUT_CONTROLLER_ADDED || event.type == PROTEUS_INPUT_CONTROLLER_REMOVED) {
                    printf("controller %s id=%" PRId64 "\n",
                        event.type == PROTEUS_INPUT_CONTROLLER_ADDED ? "added" : "removed", event.device_id);
                    print_devices(registry);
                } else if (event.type == PROTEUS_INPUT_CONTROLLER_AXIS) {
                    printf("axis id=%" PRId64 " control=%d value=%+.3f\n", event.device_id, event.control, event.value);
                } else if (event.type == PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN ||
                           event.type == PROTEUS_INPUT_CONTROLLER_BUTTON_UP) {
                    const int down = event.type == PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN;
                    printf("button id=%" PRId64 " control=%d %s action=%u\n",
                        event.device_id, event.control, down ? "down" : "up", event.action);
                    if (down && event.action == PROTEUS_ACTION_ACCEPT) {
                        void *controller = proteus_sdl2_controller_open(event.device_id);
                        if (controller) {
                            const int rumble = proteus_sdl2_controller_has_rumble(controller);
                            if (rumble == 1) {
                                const int result = proteus_sdl2_controller_rumble(controller, 12000, 24000, 120);
                                printf("accept rumble result=%d\n", result);
                            } else printf("accept: rumble unavailable\n");
                            proteus_sdl2_controller_close(controller);
                        }
                    }
                } else if (event.type == PROTEUS_INPUT_CONTROLLER_ACCELEROMETER ||
                           event.type == PROTEUS_INPUT_CONTROLLER_GYROSCOPE) {
                    printf("sensor id=%" PRId64 " kind=%s x=%+.3f y=%+.3f z=%+.3f\n",
                        event.device_id,
                        event.type == PROTEUS_INPUT_CONTROLLER_ACCELEROMETER ? "accel" : "gyro",
                        event.x, event.y, event.value);
                } else if (event.type == PROTEUS_INPUT_QUIT) {
                    duration_ms = (uint32_t)(SDL_GetTicks() - started);
                    break;
                }
            }
        } while (polled == 1);
        SDL_Delay(8);
    }
    proteus_input_device_registry_destroy(registry);
    proteus_sdl2_shutdown();
    return 0;
}
