#include <proteus/sdl2.h>

#include <SDL.h>

#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void push(SDL_Event& event) {
    require(SDL_PushEvent(&event) == 1, "SDL_PushEvent rejected the synthetic input event");
}
}

int main() {
    try {
        require(proteus_sdl2_init() == 0, proteus_sdl2_error());
        SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
        ProteusInputEventV2 sensor_event{};
        ProteusInputEvent event{};
        require(proteus_sdl2_poll_event(nullptr) == -1, "Null output pointer was accepted");

        SDL_Event key{};
        key.type = SDL_KEYDOWN;
        key.key.type = SDL_KEYDOWN;
        key.key.keysym.scancode = SDL_SCANCODE_RETURN;
        key.key.keysym.mod = KMOD_SHIFT;
        push(key);
        require(proteus_sdl2_poll_event(&event) == 1 && event.type == PROTEUS_INPUT_KEY_DOWN &&
            event.control == SDL_SCANCODE_RETURN && (event.modifiers & KMOD_SHIFT) &&
            event.action == PROTEUS_ACTION_ACCEPT,
            "Keyboard event translation failed");
        require(proteus_sdl2_translate_event(nullptr, &event) == -1 &&
                proteus_sdl2_translate_event(&key, nullptr) == -1,
            "SDL event translator accepted a null argument");
        require(proteus_sdl2_translate_event(&key, &event) == 1 &&
                event.type == PROTEUS_INPUT_KEY_DOWN && event.control == SDL_SCANCODE_RETURN &&
                event.action == PROTEUS_ACTION_ACCEPT,
            "Direct SDL keyboard event translation failed");
        SDL_Event pointer{};
        pointer.type = SDL_MOUSEBUTTONDOWN;
        pointer.button.button = SDL_BUTTON_LEFT;
        pointer.button.x = 123;
        pointer.button.y = 45;
        require(proteus_sdl2_translate_event(&pointer, &event) == 1 &&
                event.type == PROTEUS_INPUT_MOUSE_BUTTON_DOWN && event.x == 123 && event.y == 45,
            "Direct SDL pointer event translation failed");
        SDL_Event controller_event{};
        controller_event.type = SDL_CONTROLLERBUTTONDOWN;
        controller_event.cbutton.which = 7;
        controller_event.cbutton.button = SDL_CONTROLLER_BUTTON_A;
        controller_event.cbutton.state = SDL_PRESSED;
        require(proteus_sdl2_translate_event(&controller_event, &event) == 1 &&
                event.type == PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN && event.device_id == 7 &&
                event.action == PROTEUS_ACTION_ACCEPT,
            "Direct SDL controller event translation failed");
        SDL_Event touch{};
        touch.type = SDL_FINGERDOWN;
        touch.tfinger.touchId = 3;
        touch.tfinger.fingerId = 4;
        touch.tfinger.x = .25f;
        touch.tfinger.y = .75f;
        touch.tfinger.pressure = .5f;
        require(proteus_sdl2_translate_event(&touch, &event) == 1 &&
                event.type == PROTEUS_INPUT_TOUCH_DOWN && event.device_id == 3 &&
                event.contact_id == 4 && event.x == .25f && event.y == .75f,
            "Direct SDL touch event translation failed");
        SDL_Event unsupported{};
        unsupported.type = SDL_USEREVENT;
        require(proteus_sdl2_translate_event(&unsupported, &event) == 0 &&
                event.type == PROTEUS_INPUT_NONE,
            "Unrecognized SDL event was not cleared and rejected");
        require(proteus_sdl2_map_key_action(SDL_SCANCODE_UP) == PROTEUS_ACTION_UP &&
            proteus_sdl2_map_controller_button_action(SDL_CONTROLLER_BUTTON_A) == PROTEUS_ACTION_ACCEPT &&
            proteus_sdl2_map_controller_button_action(SDL_CONTROLLER_BUTTON_DPAD_DOWN) == PROTEUS_ACTION_DOWN &&
            proteus_sdl2_map_controller_axis_action(SDL_CONTROLLER_AXIS_LEFTY, -16000) == PROTEUS_ACTION_UP &&
            proteus_sdl2_map_controller_axis_action(SDL_CONTROLLER_AXIS_RIGHTY, 16000) == PROTEUS_ACTION_DOWN &&
            proteus_sdl2_map_controller_axis_action(SDL_CONTROLLER_AXIS_LEFTX, 32767) == PROTEUS_ACTION_NONE,
            "SDL controls did not map to portable semantic actions");

#if SDL_VERSION_ATLEAST(2, 0, 14)
        SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
        SDL_Event sensor{};
        sensor.type = SDL_CONTROLLERSENSORUPDATE;
        sensor.csensor.type = SDL_CONTROLLERSENSORUPDATE;
        sensor.csensor.timestamp = 1234;
        sensor.csensor.which = 77;
        sensor.csensor.sensor = SDL_SENSOR_ACCEL;
        sensor.csensor.data[0] = 1.25f;
        sensor.csensor.data[1] = -2.5f;
        sensor.csensor.data[2] = 9.75f;
        push(sensor);
        require(proteus_sdl2_poll_event_v2(&sensor_event) == 1 &&
            sensor_event.type == PROTEUS_INPUT_CONTROLLER_ACCELEROMETER && sensor_event.device_id == 77 &&
            sensor_event.timestamp_ms != 0 && sensor_event.x == 1.25f && sensor_event.y == -2.5f && sensor_event.value == 9.75f,
            "Controller accelerometer translation failed");
#endif

        SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
        const int virtual_device = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN, 2, 1, 0);
        require(virtual_device >= 0, "SDL could not attach a virtual joystick");
        const SDL_JoystickID virtual_instance = SDL_JoystickGetDeviceInstanceID(virtual_device);
        SDL_JoystickGUID virtual_guid = SDL_JoystickGetDeviceGUID(virtual_device);
        char guid_text[33]{};
        SDL_JoystickGetGUIDString(virtual_guid, guid_text, sizeof(guid_text));
        const std::string mapping = std::string(guid_text) +
            ",Proteus Virtual Pad,a:b0,b:b1,leftx:a0,lefty:a1,platform:Linux";
        require(proteus_sdl2_add_controller_mapping(mapping.c_str()) >= 0 &&
            SDL_IsGameController(virtual_device) == SDL_TRUE,
            "SDL controller profile mapping was not installed for the virtual device");
        ProteusInputDeviceRegistry* registry = proteus_input_device_registry_create();
        require(registry != nullptr, "Input device registry allocation failed");
        require(proteus_sdl2_update_device_registry(nullptr, &controller_event) ==
                    PROTEUS_INPUT_DEVICE_ERROR &&
                proteus_sdl2_update_device_registry(registry, nullptr) ==
                    PROTEUS_INPUT_DEVICE_ERROR,
            "SDL device registry bridge accepted null arguments");
        require(proteus_sdl2_poll_event_with_registry(registry, nullptr, nullptr) == -1,
            "SDL registry polling accepted null outputs");
        ProteusInputDeviceResult registry_result = PROTEUS_INPUT_DEVICE_ERROR;
        bool controller_added = false;
        for (int attempt = 0; attempt < 16 && !controller_added; ++attempt) {
            const int poll_result = proteus_sdl2_poll_event_with_registry(
                registry, &event, &registry_result);
            require(poll_result >= 0 && registry_result == PROTEUS_INPUT_DEVICE_OK,
                "SDL registry polling failed during controller add");
            controller_added = poll_result == 1 &&
                event.type == PROTEUS_INPUT_CONTROLLER_ADDED &&
                event.device_id == virtual_instance;
        }
        require(controller_added && proteus_input_device_registry_count(registry) == 1,
            "SDL controller hot-plug did not register the virtual device");
        ProteusInputDeviceInfo registered_device{};
        registered_device.struct_size = sizeof(registered_device);
        require(proteus_input_device_registry_find(registry, virtual_instance,
                    &registered_device) == PROTEUS_INPUT_DEVICE_OK &&
                registered_device.device_type == PROTEUS_INPUT_DEVICE_GAMEPAD &&
                (registered_device.capabilities & PROTEUS_INPUT_CAP_BUTTONS) &&
                (registered_device.capabilities & PROTEUS_INPUT_CAP_AXES) &&
                !(registered_device.capabilities & PROTEUS_INPUT_CAP_RUMBLE),
            "SDL virtual controller capabilities were not reported accurately");
        SDL_Event duplicate_device_added{};
        duplicate_device_added.type = SDL_JOYDEVICEADDED;
        duplicate_device_added.jdevice.which = virtual_device;
        require(proteus_sdl2_update_device_registry(registry, &duplicate_device_added) ==
                    PROTEUS_INPUT_DEVICE_OK &&
                proteus_input_device_registry_count(registry) == 1,
            "SDL duplicate hot-plug notification registered a second device");
        require(proteus_input_device_registry_assign_player(registry, virtual_instance, 0) ==
                    PROTEUS_INPUT_DEVICE_OK,
            "SDL-registered controller could not be assigned to a player");
        void* controller = proteus_sdl2_controller_open(virtual_instance);
        require(controller != nullptr &&
            proteus_sdl2_controller_instance_id(controller) == virtual_instance,
            "Mapped virtual controller did not open with its stable instance ID");
        require(proteus_sdl2_controller_has_sensor(controller,
                    PROTEUS_CONTROLLER_SENSOR_ACCELEROMETER) == 0 &&
                proteus_sdl2_controller_set_sensor_enabled(controller,
                    PROTEUS_CONTROLLER_SENSOR_ACCELEROMETER, 1) == 1,
            "Absent virtual-controller sensor was not reported as unsupported");
        require(proteus_sdl2_controller_has_rumble(controller) == 0 &&
                proteus_sdl2_controller_rumble(controller, 0xffff, 0xffff, 100) == 1,
            "Absent virtual-controller rumble was not reported as unsupported");
        proteus_sdl2_controller_close(controller);
        SDL_Joystick* joystick = SDL_JoystickOpen(virtual_device);
        require(joystick != nullptr, "SDL could not open its virtual joystick");
        SDL_JoystickUpdate();
        SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
        require(SDL_JoystickSetVirtualAxis(joystick, 0, -32768) == 0,
            "SDL could not set the virtual joystick axis");
        SDL_JoystickUpdate();
        bool axis_seen = false;
        for (int attempt = 0; attempt < 16 && !axis_seen; ++attempt) {
            if (proteus_sdl2_poll_event(&event) != 1) break;
            axis_seen = event.type == PROTEUS_INPUT_CONTROLLER_AXIS && event.control == 0 &&
                event.device_id == SDL_JoystickInstanceID(joystick) &&
                std::fabs(event.value + 1.f) < .0001f && event.action == PROTEUS_ACTION_NONE;
        }
        require(axis_seen, "Joystick axis translation or normalization failed");
        SDL_JoystickClose(joystick);
        SDL_JoystickDetachVirtual(virtual_device);
        bool controller_removed = false;
        for (int attempt = 0; attempt < 16 && !controller_removed; ++attempt) {
            const int poll_result = proteus_sdl2_poll_event_with_registry(
                registry, &event, &registry_result);
            require(poll_result >= 0 && registry_result == PROTEUS_INPUT_DEVICE_OK,
                "SDL registry polling failed during controller removal");
            controller_removed = poll_result == 1 &&
                event.type == PROTEUS_INPUT_CONTROLLER_REMOVED &&
                event.device_id == virtual_instance;
        }
        require(controller_removed && proteus_input_device_registry_count(registry) == 0,
            "SDL controller hot-unplug did not remove the device");
        proteus_input_device_registry_destroy(registry);
        SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);

        SDL_Event quit{};
        quit.type = SDL_QUIT;
        push(quit);
        SDL_Event mouse{};
        mouse.type = SDL_MOUSEMOTION;
        mouse.motion.type = SDL_MOUSEMOTION;
        mouse.motion.x = 37;
        mouse.motion.y = 91;
        push(mouse);
        require(proteus_sdl2_poll_quit() == 1, "Quit polling failed to observe SDL_QUIT");
        require(proteus_sdl2_poll_event(&event) == 1 && event.type == PROTEUS_INPUT_MOUSE_MOVE &&
            event.x == 37.f && event.y == 91.f,
            "Quit polling consumed a pending non-quit input event");

        proteus_sdl2_shutdown();
        std::puts("SDL2 input C ABI translation passed");
        return 0;
    } catch (const std::exception& error) {
        proteus_sdl2_shutdown();
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
