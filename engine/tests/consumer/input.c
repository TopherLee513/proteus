#include <proteus/input.h>

int main(void) {
    ProteusInputDeviceRegistry* registry = proteus_input_device_registry_create();
    if (!registry) return 1;
    if (proteus_input_device_registry_add(registry, 7,
            PROTEUS_INPUT_DEVICE_GAMEPAD,
            PROTEUS_INPUT_CAP_BUTTONS | PROTEUS_INPUT_CAP_AXES) !=
        PROTEUS_INPUT_DEVICE_OK) {
        proteus_input_device_registry_destroy(registry);
        return 2;
    }
    ProteusInputDeviceInfo info = {0};
    info.struct_size = sizeof(info);
    const int ok = proteus_input_device_registry_get(registry, 0, &info) ==
            PROTEUS_INPUT_DEVICE_OK &&
        info.device_id == 7 && info.connected &&
        (info.capabilities & PROTEUS_INPUT_CAP_AXES) != 0;
    proteus_input_device_registry_destroy(registry);
    return ok ? 0 : 3;
}
