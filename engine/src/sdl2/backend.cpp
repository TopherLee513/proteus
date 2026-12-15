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

bool translate_event(const SDL_Event& source, ProteusInputEvent& target) {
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
        return true;
    case SDL_CONTROLLERAXISMOTION:
        target.type = PROTEUS_INPUT_CONTROLLER_AXIS;
        target.device_id = source.caxis.which;
        target.control = static_cast<int32_t>(source.caxis.axis);
        target.value = std::max(-1.f, std::min(1.f, static_cast<float>(source.caxis.value) / 32767.f));
        return true;
    case SDL_JOYAXISMOTION:
        target.type = PROTEUS_INPUT_CONTROLLER_AXIS;
        target.device_id = source.jaxis.which;
        target.control = static_cast<int32_t>(source.jaxis.axis);
        target.value = std::max(-1.f, std::min(1.f, static_cast<float>(source.jaxis.value) / 32767.f));
        return true;
    case SDL_JOYBUTTONDOWN:
    case SDL_JOYBUTTONUP:
        target.type = source.type == SDL_JOYBUTTONDOWN
            ? PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN : PROTEUS_INPUT_CONTROLLER_BUTTON_UP;
        target.device_id = source.jbutton.which;
        target.control = static_cast<int32_t>(source.jbutton.button);
        target.value = source.jbutton.state == SDL_PRESSED ? 1.f : 0.f;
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
}

int proteus_sdl2_init(void) { return SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER); }
void proteus_sdl2_shutdown(void) { quit_requested = 0; SDL_Quit(); }
int proteus_sdl2_poll_quit(void) {
    SDL_Event event;
    while (SDL_PeepEvents(&event, 1, SDL_GETEVENT, SDL_QUIT, SDL_QUIT) == 1) quit_requested = 1;
    return quit_requested;
}
int proteus_sdl2_poll_event(ProteusInputEvent* event) {
    if (!event) return -1;
    SDL_Event source;
    while (SDL_PollEvent(&source)) if (translate_event(source, *event)) return 1;
    std::memset(event, 0, sizeof(*event));
    return 0;
}
const char* proteus_sdl2_error(void) { return SDL_GetError(); }
