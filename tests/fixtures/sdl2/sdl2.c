#include <SDL.h>

struct SDL_Joystick { SDL_JoystickID instance_id; };
struct SDL_GameController { SDL_Joystick joystick; };

int SDL_Init(Uint32 flags) { (void)flags; return 0; }
void SDL_Quit(void) {}
int SDL_PollEvent(SDL_Event *event) { (void)event; return 0; }
int SDL_PeepEvents(SDL_Event *events, int count, int action, Uint32 min_type, Uint32 max_type) {
  (void)events; (void)count; (void)action; (void)min_type; (void)max_type; return 0;
}
const char *SDL_GetError(void) { return "fixture"; }
SDL_JoystickID SDL_JoystickGetDeviceInstanceID(int device_index) { return device_index; }
int SDL_GameControllerAddMapping(const char *mapping) { (void)mapping; return 0; }
int SDL_GameControllerAddMappingsFromFile(const char *path) { (void)path; return 0; }
int SDL_NumJoysticks(void) { return 0; }
SDL_GameController *SDL_GameControllerOpen(int device_index) { (void)device_index; return 0; }
void SDL_GameControllerClose(SDL_GameController *controller) { (void)controller; }
SDL_Joystick *SDL_GameControllerGetJoystick(SDL_GameController *controller) {
  return controller ? &controller->joystick : 0;
}
SDL_JoystickID SDL_JoystickInstanceID(SDL_Joystick *joystick) {
  return joystick ? joystick->instance_id : -1;
}
