#include <proteus/sdl2.h>
#include <proteus/sdl2_compat.h>

#include <algorithm>
#include <cstring>

namespace {
int quit_requested = 0;

int64_t device_instance_id(int device_index) {
    const SDL_JoystickID instance_id = SDL_JoystickGetDeviceInstanceID(device_index);
    return instance_id < 0 ? device_index : instance_id;
}

uint32_t action_for_key(SDL_Scancode key) {
    switch (key) {
    case SDL_SCANCODE_UP: return PROTEUS_ACTION_UP;
    case SDL_SCANCODE_DOWN: return PROTEUS_ACTION_DOWN;
    case SDL_SCANCODE_LEFT: return PROTEUS_ACTION_LEFT;
    case SDL_SCANCODE_RIGHT: return PROTEUS_ACTION_RIGHT;
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_SPACE: return PROTEUS_ACTION_ACCEPT;
    case SDL_SCANCODE_ESCAPE: return PROTEUS_ACTION_CANCEL;
    default: return PROTEUS_ACTION_NONE;
    }
}

uint32_t action_for_controller_button(int button) {
    switch (button) {
    case SDL_CONTROLLER_BUTTON_DPAD_UP: return PROTEUS_ACTION_UP;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return PROTEUS_ACTION_DOWN;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return PROTEUS_ACTION_LEFT;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return PROTEUS_ACTION_RIGHT;
    case SDL_CONTROLLER_BUTTON_A: return PROTEUS_ACTION_ACCEPT;
    case SDL_CONTROLLER_BUTTON_B: return PROTEUS_ACTION_CANCEL;
    default: return PROTEUS_ACTION_NONE;
    }
}

uint32_t action_for_axis(int axis, int16_t value) {
    constexpr int16_t threshold = 16000;
    if (axis == SDL_CONTROLLER_AXIS_LEFTY || axis == SDL_CONTROLLER_AXIS_RIGHTY) {
        if (value <= -threshold) return PROTEUS_ACTION_UP;
        if (value >= threshold) return PROTEUS_ACTION_DOWN;
    }
    return PROTEUS_ACTION_NONE;
}

bool translate_event(const SDL_Event& source, ProteusInputEventV2& target) {
    std::memset(&target, 0, sizeof(target));
    switch (source.type) {
    case SDL_QUIT:
        target.type = PROTEUS_INPUT_QUIT;
        quit_requested = 1;
        return true;
    case SDL_KEYDOWN:
    case SDL_KEYUP:
        target.type = source.type == SDL_KEYDOWN ? PROTEUS_INPUT_KEY_DOWN : PROTEUS_INPUT_KEY_UP;
        target.control = static_cast<int32_t>(source.key.keysym.scancode);
        target.modifiers = static_cast<uint32_t>(source.key.keysym.mod);
        target.value = source.key.repeat ? 1.f : 0.f;
        target.action = proteus_sdl2_map_key_action(source.key.keysym.scancode);
        return true;
    case SDL_MOUSEMOTION:
        target.type = PROTEUS_INPUT_MOUSE_MOVE;
        target.x = static_cast<float>(source.motion.x);
        target.y = static_cast<float>(source.motion.y);
        target.value = static_cast<float>(source.motion.state);
        return true;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
        target.type = source.type == SDL_MOUSEBUTTONDOWN
            ? PROTEUS_INPUT_MOUSE_BUTTON_DOWN : PROTEUS_INPUT_MOUSE_BUTTON_UP;
        target.control = static_cast<int32_t>(source.button.button);
        target.x = static_cast<float>(source.button.x);
        target.y = static_cast<float>(source.button.y);
        return true;
    case SDL_CONTROLLERDEVICEADDED:
        target.type = PROTEUS_INPUT_CONTROLLER_ADDED;
        target.device_id = device_instance_id(source.cdevice.which);
        return true;
    case SDL_CONTROLLERDEVICEREMOVED:
        target.type = PROTEUS_INPUT_CONTROLLER_REMOVED;
        target.device_id = source.cdevice.which;
        return true;
    case SDL_CONTROLLERBUTTONDOWN:
    case SDL_CONTROLLERBUTTONUP:
        target.type = source.type == SDL_CONTROLLERBUTTONDOWN
            ? PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN : PROTEUS_INPUT_CONTROLLER_BUTTON_UP;
        target.device_id = source.cbutton.which;
        target.control = static_cast<int32_t>(source.cbutton.button);
        target.value = source.cbutton.state == SDL_PRESSED ? 1.f : 0.f;
        target.action = proteus_sdl2_map_controller_button_action(source.cbutton.button);
        return true;
    case SDL_CONTROLLERAXISMOTION:
        target.type = PROTEUS_INPUT_CONTROLLER_AXIS;
        target.device_id = source.caxis.which;
        target.control = static_cast<int32_t>(source.caxis.axis);
        target.value = std::max(-1.f, std::min(1.f, static_cast<float>(source.caxis.value) / 32767.f));
        target.action = proteus_sdl2_map_controller_axis_action(source.caxis.axis, source.caxis.value);
        return true;
#if SDL_VERSION_ATLEAST(2, 0, 14)
    case SDL_CONTROLLERSENSORUPDATE:
        if (source.csensor.sensor != SDL_SENSOR_ACCEL && source.csensor.sensor != SDL_SENSOR_GYRO)
            return false;
        target.type = source.csensor.sensor == SDL_SENSOR_ACCEL
            ? PROTEUS_INPUT_CONTROLLER_ACCELEROMETER : PROTEUS_INPUT_CONTROLLER_GYROSCOPE;
        target.device_id = source.csensor.which;
        target.x = source.csensor.data[0];
        target.y = source.csensor.data[1];
        target.value = source.csensor.data[2];
        target.timestamp_ms = source.csensor.timestamp;
        return true;
#endif
    case SDL_JOYAXISMOTION:
        target.type = PROTEUS_INPUT_CONTROLLER_AXIS;
        target.device_id = source.jaxis.which;
        target.control = static_cast<int32_t>(source.jaxis.axis);
        target.value = std::max(-1.f, std::min(1.f, static_cast<float>(source.jaxis.value) / 32767.f));
        target.action = proteus_sdl2_map_controller_axis_action(source.jaxis.axis, source.jaxis.value);
        return true;
    case SDL_JOYBUTTONDOWN:
    case SDL_JOYBUTTONUP:
        target.type = source.type == SDL_JOYBUTTONDOWN
            ? PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN : PROTEUS_INPUT_CONTROLLER_BUTTON_UP;
        target.device_id = source.jbutton.which;
        target.control = static_cast<int32_t>(source.jbutton.button);
        target.value = source.jbutton.state == SDL_PRESSED ? 1.f : 0.f;
        target.action = source.jbutton.button == 0 ? PROTEUS_ACTION_ACCEPT
            : source.jbutton.button == 1 ? PROTEUS_ACTION_CANCEL : PROTEUS_ACTION_NONE;
        return true;
    case SDL_JOYDEVICEADDED:
        target.type = PROTEUS_INPUT_CONTROLLER_ADDED;
        target.device_id = device_instance_id(source.jdevice.which);
        return true;
    case SDL_JOYDEVICEREMOVED:
        target.type = PROTEUS_INPUT_CONTROLLER_REMOVED;
        target.device_id = source.jdevice.which;
        return true;
    case SDL_FINGERDOWN:
    case SDL_FINGERUP:
    case SDL_FINGERMOTION:
        target.type = source.type == SDL_FINGERDOWN ? PROTEUS_INPUT_TOUCH_DOWN
            : source.type == SDL_FINGERUP ? PROTEUS_INPUT_TOUCH_UP : PROTEUS_INPUT_TOUCH_MOVE;
        target.device_id = static_cast<int64_t>(source.tfinger.touchId);
        target.x = source.tfinger.x;
        target.y = source.tfinger.y;
        target.value = source.tfinger.pressure;
        target.contact_id = static_cast<int64_t>(source.tfinger.fingerId);
        return true;
    default:
        return false;
    }
}

ProteusInputDeviceResult register_sdl_device(ProteusInputDeviceRegistry* registry,
                                             int device_index) {
    if (device_index < 0 || device_index >= SDL_NumJoysticks())
        return PROTEUS_INPUT_DEVICE_ERROR;
    const SDL_JoystickID instance_id = SDL_JoystickGetDeviceInstanceID(device_index);
    if (instance_id < 0) return PROTEUS_INPUT_DEVICE_ERROR;

    ProteusInputDeviceInfo existing{};
    existing.struct_size = sizeof(existing);
    if (proteus_input_device_registry_find(registry, instance_id, &existing) ==
        PROTEUS_INPUT_DEVICE_OK) {
        return PROTEUS_INPUT_DEVICE_OK;
    }

    SDL_Joystick* joystick = SDL_JoystickOpen(device_index);
    if (!joystick) return PROTEUS_INPUT_DEVICE_ERROR;
    uint64_t capabilities = 0;
    if (SDL_JoystickNumButtons(joystick) > 0) capabilities |= PROTEUS_INPUT_CAP_BUTTONS;
    if (SDL_JoystickNumAxes(joystick) > 0) capabilities |= PROTEUS_INPUT_CAP_AXES;
    if (SDL_JoystickNumHats(joystick) > 0) capabilities |= PROTEUS_INPUT_CAP_BUTTONS;
#if SDL_VERSION_ATLEAST(2, 0, 18)
    if (SDL_JoystickHasRumble(joystick) == SDL_TRUE)
        capabilities |= PROTEUS_INPUT_CAP_RUMBLE;
#endif

    uint32_t device_type = PROTEUS_INPUT_DEVICE_OTHER;
    if (SDL_IsGameController(device_index) == SDL_TRUE) {
        device_type = PROTEUS_INPUT_DEVICE_GAMEPAD;
#if SDL_VERSION_ATLEAST(2, 0, 14)
        SDL_GameController* controller = SDL_GameControllerOpen(device_index);
        if (controller) {
            if (SDL_GameControllerHasSensor(controller, SDL_SENSOR_ACCEL) == SDL_TRUE)
                capabilities |= PROTEUS_INPUT_CAP_ACCELEROMETER;
            if (SDL_GameControllerHasSensor(controller, SDL_SENSOR_GYRO) == SDL_TRUE)
                capabilities |= PROTEUS_INPUT_CAP_GYROSCOPE;
            SDL_GameControllerClose(controller);
        }
#endif
    }
    SDL_JoystickClose(joystick);
    return proteus_input_device_registry_add(registry, instance_id, device_type,
                                              capabilities);
}
}

int proteus_sdl2_init(void) { return SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER); }
void proteus_sdl2_shutdown(void) { quit_requested = 0; SDL_Quit(); }
uint32_t proteus_sdl2_map_key_action(int32_t scancode) {
    return action_for_key(static_cast<SDL_Scancode>(scancode));
}
uint32_t proteus_sdl2_map_controller_button_action(int32_t button) {
    return action_for_controller_button(button);
}
uint32_t proteus_sdl2_map_controller_axis_action(int32_t axis, int16_t value) {
    return action_for_axis(axis, value);
}
int proteus_sdl2_add_controller_mapping(const char *mapping) {
    if (!mapping || !*mapping) return -1;
    return SDL_GameControllerAddMapping(mapping);
}
int proteus_sdl2_load_controller_mappings(const char *path) {
    if (!path || !*path) return -1;
    return SDL_GameControllerAddMappingsFromFile(path);
}
ProteusInputDeviceResult proteus_sdl2_update_device_registry(
    ProteusInputDeviceRegistry* registry, const void* sdl_event) {
    if (!registry || !sdl_event) return PROTEUS_INPUT_DEVICE_ERROR;
    const auto& event = *static_cast<const SDL_Event*>(sdl_event);
    if (event.type == SDL_CONTROLLERDEVICEADDED)
        return register_sdl_device(registry, event.cdevice.which);
    if (event.type == SDL_JOYDEVICEADDED)
        return register_sdl_device(registry, event.jdevice.which);
    if (event.type == SDL_CONTROLLERDEVICEREMOVED) {
        const auto result = proteus_input_device_registry_remove(registry, event.cdevice.which);
        return result == PROTEUS_INPUT_DEVICE_NOT_FOUND ? PROTEUS_INPUT_DEVICE_OK : result;
    }
    if (event.type == SDL_JOYDEVICEREMOVED) {
        const auto result = proteus_input_device_registry_remove(registry, event.jdevice.which);
        return result == PROTEUS_INPUT_DEVICE_NOT_FOUND ? PROTEUS_INPUT_DEVICE_OK : result;
    }
    return PROTEUS_INPUT_DEVICE_OK;
}
int proteus_sdl2_poll_event_with_registry(
    ProteusInputDeviceRegistry* registry, ProteusInputEvent* event,
    ProteusInputDeviceResult* registry_result) {
    if (!registry || !event || !registry_result) return -1;
    std::memset(event, 0, sizeof(*event));
    *registry_result = PROTEUS_INPUT_DEVICE_OK;
    SDL_Event source{};
    ProteusInputEventV2 versioned{};
    while (SDL_PollEvent(&source)) {
        const auto update_result = proteus_sdl2_update_device_registry(registry, &source);
        if (update_result != PROTEUS_INPUT_DEVICE_OK &&
            *registry_result == PROTEUS_INPUT_DEVICE_OK) {
            *registry_result = update_result;
        }
        if (!translate_event(source, versioned)) continue;
        event->type = versioned.type;
        event->device_id = versioned.device_id;
        event->control = versioned.control;
        event->modifiers = versioned.modifiers;
        event->value = versioned.value;
        event->x = versioned.x;
        event->y = versioned.y;
        event->contact_id = versioned.contact_id;
        event->action = versioned.action;
        return 1;
    }
    return 0;
}
void *proteus_sdl2_controller_open(int64_t device_id) {
    if (device_id < 0) return nullptr;
    const int count = SDL_NumJoysticks();
    for (int device_index = 0; device_index < count; ++device_index) {
        if (device_instance_id(device_index) == device_id)
            return SDL_GameControllerOpen(device_index);
    }
    return nullptr;
}
void proteus_sdl2_controller_close(void *controller) {
    if (controller) SDL_GameControllerClose(static_cast<SDL_GameController *>(controller));
}
int32_t proteus_sdl2_controller_instance_id(void *controller) {
    if (!controller) return -1;
    SDL_Joystick *joystick = SDL_GameControllerGetJoystick(static_cast<SDL_GameController *>(controller));
    return joystick ? static_cast<int32_t>(SDL_JoystickInstanceID(joystick)) : -1;
}
#if SDL_VERSION_ATLEAST(2, 0, 14)
namespace {
int sdl_sensor_type(uint32_t sensor) {
    if (sensor == PROTEUS_CONTROLLER_SENSOR_ACCELEROMETER) return SDL_SENSOR_ACCEL;
    if (sensor == PROTEUS_CONTROLLER_SENSOR_GYROSCOPE) return SDL_SENSOR_GYRO;
    return -1;
}
}
#endif
int proteus_sdl2_controller_has_sensor(void *controller, uint32_t sensor) {
    if (!controller) return -1;
#if SDL_VERSION_ATLEAST(2, 0, 14)
    const int type = sdl_sensor_type(sensor);
    if (type < 0) return -1;
    return SDL_GameControllerHasSensor(static_cast<SDL_GameController *>(controller),
        static_cast<SDL_SensorType>(type)) == SDL_TRUE ? 1 : 0;
#else
    return sensor == PROTEUS_CONTROLLER_SENSOR_ACCELEROMETER ||
        sensor == PROTEUS_CONTROLLER_SENSOR_GYROSCOPE ? 0 : -1;
#endif
}
int proteus_sdl2_controller_set_sensor_enabled(void *controller, uint32_t sensor, int enabled) {
    if (!controller || (enabled != 0 && enabled != 1)) return -1;
#if SDL_VERSION_ATLEAST(2, 0, 14)
    const int type = sdl_sensor_type(sensor);
    if (type < 0) return -1;
    auto *native = static_cast<SDL_GameController *>(controller);
    if (SDL_GameControllerHasSensor(native, static_cast<SDL_SensorType>(type)) != SDL_TRUE) return 1;
    return SDL_GameControllerSetSensorEnabled(native, static_cast<SDL_SensorType>(type),
        enabled ? SDL_TRUE : SDL_FALSE) == 0 ? 0 : -1;
#else
    (void)sensor;
    (void)enabled;
    return sensor == PROTEUS_CONTROLLER_SENSOR_ACCELEROMETER ||
        sensor == PROTEUS_CONTROLLER_SENSOR_GYROSCOPE ? 1 : -1;
#endif
}
int proteus_sdl2_controller_has_rumble(void *controller) {
    if (!controller) return -1;
#if SDL_VERSION_ATLEAST(2, 0, 18)
    return SDL_GameControllerHasRumble(static_cast<SDL_GameController *>(controller)) == SDL_TRUE ? 1 : 0;
#else
    return 0;
#endif
}
int proteus_sdl2_controller_rumble(void *controller, uint16_t low_frequency,
                                   uint16_t high_frequency, uint32_t duration_ms) {
    if (!controller) return -1;
#if SDL_VERSION_ATLEAST(2, 0, 9)
#if SDL_VERSION_ATLEAST(2, 0, 18)
    if (SDL_GameControllerHasRumble(static_cast<SDL_GameController *>(controller)) != SDL_TRUE) return 1;
#endif
    return SDL_GameControllerRumble(static_cast<SDL_GameController *>(controller),
        low_frequency, high_frequency, duration_ms) == 0 ? 0 : 1;
#else
    (void)low_frequency;
    (void)high_frequency;
    (void)duration_ms;
    return 1;
#endif
}
int proteus_sdl2_poll_quit(void) {
    SDL_Event event;
    while (SDL_PeepEvents(&event, 1, SDL_GETEVENT, SDL_QUIT, SDL_QUIT) == 1) quit_requested = 1;
    return quit_requested;
}
int proteus_sdl2_poll_event(ProteusInputEvent* event) {
    if (!event) return -1;
    ProteusInputEventV2 versioned{};
    const int result = proteus_sdl2_poll_event_v2(&versioned);
    event->type = versioned.type;
    event->device_id = versioned.device_id;
    event->control = versioned.control;
    event->modifiers = versioned.modifiers;
    event->value = versioned.value;
    event->x = versioned.x;
    event->y = versioned.y;
    event->contact_id = versioned.contact_id;
    event->action = versioned.action;
    return result;
}
int proteus_sdl2_poll_event_v2(ProteusInputEventV2* event) {
    if (!event) return -1;
    SDL_Event source;
    while (SDL_PollEvent(&source)) if (translate_event(source, *event)) return 1;
    std::memset(event, 0, sizeof(*event));
    return 0;
}
int proteus_sdl2_translate_event(const void* sdl_event, ProteusInputEvent* event) {
    if (!sdl_event || !event) return -1;
    ProteusInputEventV2 versioned{};
    if (!translate_event(*static_cast<const SDL_Event*>(sdl_event), versioned)) {
        std::memset(event, 0, sizeof(*event));
        return 0;
    }
    event->type = versioned.type;
    event->device_id = versioned.device_id;
    event->control = versioned.control;
    event->modifiers = versioned.modifiers;
    event->value = versioned.value;
    event->x = versioned.x;
    event->y = versioned.y;
    event->contact_id = versioned.contact_id;
    event->action = versioned.action;
    return 1;
}
const char* proteus_sdl2_error(void) { return SDL_GetError(); }
