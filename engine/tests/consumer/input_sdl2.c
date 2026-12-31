#include <proteus/sdl2.h>

int main(void) {
    ProteusInputDeviceRegistry* registry = proteus_input_device_registry_create();
    if (!registry) return 1;
    const ProteusInputDeviceResult result =
        proteus_sdl2_update_device_registry(registry, 0);
    proteus_input_device_registry_destroy(registry);
    return result == PROTEUS_INPUT_DEVICE_ERROR ? 0 : 2;
}
