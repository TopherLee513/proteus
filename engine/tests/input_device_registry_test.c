#include <proteus/input.h>

#include <stdio.h>
#include <stdlib.h>

static void require(int condition, const char* message) {
    if (!condition) {
        fprintf(stderr, "%s\n", message);
        exit(1);
    }
}

int main(void) {
    ProteusInputDeviceRegistry* registry = proteus_input_device_registry_create();
    require(registry != NULL, "device registry allocation failed");
    require(proteus_input_device_registry_count(registry) == 0,
            "new registry is not empty");
    require(proteus_input_device_registry_add(registry, 42,
                PROTEUS_INPUT_DEVICE_GAMEPAD,
                PROTEUS_INPUT_CAP_BUTTONS | PROTEUS_INPUT_CAP_AXES |
                    PROTEUS_INPUT_CAP_RUMBLE) == PROTEUS_INPUT_DEVICE_OK,
            "device registration failed");
    require(proteus_input_device_registry_add(registry, 42,
                PROTEUS_INPUT_DEVICE_GAMEPAD, 0) == PROTEUS_INPUT_DEVICE_DUPLICATE,
            "duplicate device ID was accepted");
    require(proteus_input_device_registry_assign_player(registry, 42, 2) ==
                PROTEUS_INPUT_DEVICE_OK,
            "player assignment failed");

    ProteusInputDeviceInfo info = {0};
    info.struct_size = sizeof(info);
    require(proteus_input_device_registry_find(registry, 42, &info) ==
                PROTEUS_INPUT_DEVICE_OK,
            "registered device lookup failed");
    require(info.device_id == 42 && info.device_type == PROTEUS_INPUT_DEVICE_GAMEPAD &&
                info.connected == 1 && info.player_index == 2 &&
                (info.capabilities & PROTEUS_INPUT_CAP_RUMBLE) != 0,
            "device snapshot did not preserve registration data");

    require(proteus_input_device_registry_assign_player(registry, 42,
                PROTEUS_INPUT_MAX_PLAYERS) == PROTEUS_INPUT_DEVICE_ERROR,
            "out-of-range player assignment was accepted");
    require(proteus_input_device_registry_find(registry, 42, &info) ==
                PROTEUS_INPUT_DEVICE_OK && info.player_index == 2,
            "invalid assignment changed the previous player");
    require(proteus_input_device_registry_remove(registry, 42) ==
                PROTEUS_INPUT_DEVICE_OK,
            "device removal failed");
    require(proteus_input_device_registry_count(registry) == 0 &&
                proteus_input_device_registry_find(registry, 42, &info) ==
                    PROTEUS_INPUT_DEVICE_NOT_FOUND,
            "removed device remains visible");
    require(proteus_input_device_registry_remove(registry, 42) ==
                PROTEUS_INPUT_DEVICE_NOT_FOUND,
            "missing device removal did not report not found");
    for (uint32_t index = 0; index < PROTEUS_INPUT_MAX_DEVICES; ++index)
        require(proteus_input_device_registry_add(registry, 1000 + index,
                    PROTEUS_INPUT_DEVICE_OTHER, 0) == PROTEUS_INPUT_DEVICE_OK,
                "registry rejected a device before reaching its capacity");
    require(proteus_input_device_registry_count(registry) == PROTEUS_INPUT_MAX_DEVICES &&
                proteus_input_device_registry_add(registry, 2000,
                    PROTEUS_INPUT_DEVICE_OTHER, 0) == PROTEUS_INPUT_DEVICE_FULL,
            "registry capacity was not enforced explicitly");
    proteus_input_device_registry_destroy(registry);
    proteus_input_device_registry_destroy(NULL);
    puts("input device registry C ABI passed");
    return 0;
}
