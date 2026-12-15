#pragma once

#include <stdint.h>

typedef uint32_t Uint32;
typedef uint8_t Uint8;
typedef uint64_t Uint64;
typedef int32_t SDL_JoystickID;
typedef int SDL_Scancode;
typedef int SDL_SensorType;
typedef struct SDL_Surface SDL_Surface;
typedef struct SDL_GameController SDL_GameController;
typedef struct SDL_Joystick SDL_Joystick;

typedef struct SDL_Keysym { int scancode; Uint32 mod; } SDL_Keysym;
typedef struct SDL_KeyboardEvent { Uint32 type; Uint8 repeat; SDL_Keysym keysym; } SDL_KeyboardEvent;
typedef struct SDL_MouseMotionEvent { Uint32 type; Uint32 state; int x, y; } SDL_MouseMotionEvent;
typedef struct SDL_MouseButtonEvent { Uint32 type; Uint8 button, state; int x, y; } SDL_MouseButtonEvent;
typedef struct SDL_ControllerDeviceEvent { Uint32 type; int which; } SDL_ControllerDeviceEvent;
typedef struct SDL_ControllerButtonEvent { Uint32 type; SDL_JoystickID which; Uint8 button, state; } SDL_ControllerButtonEvent;
typedef struct SDL_ControllerAxisEvent { Uint32 type; SDL_JoystickID which; Uint8 axis; int16_t value; } SDL_ControllerAxisEvent;
typedef struct SDL_ControllerSensorEvent { Uint32 type; SDL_JoystickID which; int sensor; float data[3]; Uint64 timestamp; } SDL_ControllerSensorEvent;
typedef struct SDL_JoyAxisEvent { Uint32 type; SDL_JoystickID which; Uint8 axis; int16_t value; } SDL_JoyAxisEvent;
typedef struct SDL_JoyButtonEvent { Uint32 type; SDL_JoystickID which; Uint8 button, state; } SDL_JoyButtonEvent;
typedef struct SDL_JoyDeviceEvent { Uint32 type; int which; } SDL_JoyDeviceEvent;
typedef struct SDL_TouchFingerEvent { Uint32 type; int64_t touchId; int64_t fingerId; float x, y, pressure; } SDL_TouchFingerEvent;
typedef union SDL_Event {
  Uint32 type;
  SDL_KeyboardEvent key;
  SDL_MouseMotionEvent motion;
  SDL_MouseButtonEvent button;
  SDL_ControllerDeviceEvent cdevice;
  SDL_ControllerButtonEvent cbutton;
  SDL_ControllerAxisEvent caxis;
  SDL_ControllerSensorEvent csensor;
  SDL_JoyAxisEvent jaxis;
  SDL_JoyButtonEvent jbutton;
  SDL_JoyDeviceEvent jdevice;
  SDL_TouchFingerEvent tfinger;
} SDL_Event;

#define SDL_INIT_VIDEO 0x00000020u
#define SDL_INIT_AUDIO 0x00000010u
#define SDL_INIT_JOYSTICK 0x00000200u
#define SDL_INIT_GAMECONTROLLER 0x00002000u
#define SDL_QUIT 0x100u
#define SDL_KEYDOWN 0x300u
#define SDL_KEYUP 0x301u
#define SDL_MOUSEMOTION 0x400u
#define SDL_MOUSEBUTTONDOWN 0x401u
#define SDL_MOUSEBUTTONUP 0x402u
#define SDL_JOYAXISMOTION 0x600u
#define SDL_JOYBUTTONDOWN 0x603u
#define SDL_JOYBUTTONUP 0x604u
#define SDL_JOYDEVICEADDED 0x605u
#define SDL_JOYDEVICEREMOVED 0x606u
#define SDL_CONTROLLERAXISMOTION 0x650u
#define SDL_CONTROLLERBUTTONDOWN 0x651u
#define SDL_CONTROLLERBUTTONUP 0x652u
#define SDL_CONTROLLERDEVICEADDED 0x653u
#define SDL_CONTROLLERDEVICEREMOVED 0x654u
#define SDL_CONTROLLERSENSORUPDATE 0x657u
#define SDL_FINGERDOWN 0x700u
#define SDL_FINGERUP 0x701u
#define SDL_FINGERMOTION 0x702u
#define SDL_GETEVENT 2
#define SDL_PRESSED 1
#define SDL_BYTEORDER 1234
#define SDL_CONTROLLER_BUTTON_A 0
#define SDL_CONTROLLER_BUTTON_B 1
#define SDL_CONTROLLER_BUTTON_DPAD_UP 11
#define SDL_CONTROLLER_BUTTON_DPAD_DOWN 12
#define SDL_CONTROLLER_BUTTON_DPAD_LEFT 13
#define SDL_CONTROLLER_BUTTON_DPAD_RIGHT 14
#define SDL_CONTROLLER_AXIS_LEFTY 1
#define SDL_CONTROLLER_AXIS_RIGHTY 3
#define SDL_SCANCODE_RETURN 40
#define SDL_SCANCODE_ESCAPE 41
#define SDL_SCANCODE_SPACE 44
#define SDL_SCANCODE_RIGHT 79
#define SDL_SCANCODE_LEFT 80
#define SDL_SCANCODE_DOWN 81
#define SDL_SCANCODE_UP 82

#ifdef __cplusplus
extern "C" {
#endif
int SDL_Init(Uint32 flags);
void SDL_Quit(void);
int SDL_PollEvent(SDL_Event *event);
int SDL_PeepEvents(SDL_Event *events, int count, int action, Uint32 min_type, Uint32 max_type);
const char *SDL_GetError(void);
SDL_JoystickID SDL_JoystickGetDeviceInstanceID(int device_index);
int SDL_GameControllerAddMapping(const char *mapping);
int SDL_GameControllerAddMappingsFromFile(const char *path);
int SDL_NumJoysticks(void);
SDL_GameController *SDL_GameControllerOpen(int device_index);
void SDL_GameControllerClose(SDL_GameController *controller);
SDL_Joystick *SDL_GameControllerGetJoystick(SDL_GameController *controller);
SDL_JoystickID SDL_JoystickInstanceID(SDL_Joystick *joystick);
#ifdef __cplusplus
}
#endif
