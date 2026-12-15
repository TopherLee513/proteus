#ifndef PROTEUS_INPUT_H
#define PROTEUS_INPUT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Stable event categories emitted by the SDL2 input bridge. */
typedef enum ProteusInputEventType {
    PROTEUS_INPUT_NONE = 0,
    PROTEUS_INPUT_QUIT = 1,
    PROTEUS_INPUT_KEY_DOWN = 2,
    PROTEUS_INPUT_KEY_UP = 3,
    PROTEUS_INPUT_MOUSE_MOVE = 4,
    PROTEUS_INPUT_MOUSE_BUTTON_DOWN = 5,
    PROTEUS_INPUT_MOUSE_BUTTON_UP = 6,
    PROTEUS_INPUT_CONTROLLER_ADDED = 7,
    PROTEUS_INPUT_CONTROLLER_REMOVED = 8,
    PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN = 9,
    PROTEUS_INPUT_CONTROLLER_BUTTON_UP = 10,
    PROTEUS_INPUT_CONTROLLER_AXIS = 11,
    PROTEUS_INPUT_TOUCH_DOWN = 12,
    PROTEUS_INPUT_TOUCH_UP = 13,
    PROTEUS_INPUT_TOUCH_MOVE = 14,
    PROTEUS_INPUT_CONTROLLER_ACCELEROMETER = 15,
    PROTEUS_INPUT_CONTROLLER_GYROSCOPE = 16
} ProteusInputEventType;

/** Semantic actions shared by native adapters and UI scene dispatch. */
typedef enum ProteusInputAction {
    PROTEUS_ACTION_NONE = 0,
    PROTEUS_ACTION_UP = 1,
    PROTEUS_ACTION_DOWN = 2,
    PROTEUS_ACTION_LEFT = 3,
    PROTEUS_ACTION_RIGHT = 4,
    PROTEUS_ACTION_ACCEPT = 5,
    PROTEUS_ACTION_CANCEL = 6
} ProteusInputAction;

/** Sensor identifiers accepted by controller sensor APIs. */
typedef enum ProteusControllerSensor {
    PROTEUS_CONTROLLER_SENSOR_ACCELEROMETER = 1,
    PROTEUS_CONTROLLER_SENSOR_GYROSCOPE = 2
} ProteusControllerSensor;

/**
 * SDL2-backed event payload with portable semantic `action` values.
 * `control` preserves the SDL scancode, mouse button, controller button, or
 * controller axis according to `type`. Controller axis `value` is normalized
 * to [-1, 1]; mouse coordinates are logical
 * pixels and touch coordinates are normalized to [0, 1]. Device IDs are
 * session-local SDL instance IDs, stable from add through remove. On touch
 * events `device_id` is the SDL touch ID and `contact_id` is the finger ID.
 */
typedef struct ProteusInputEvent {
    uint32_t type;
    int64_t device_id;
    int32_t control;
    uint32_t modifiers;
    float value;
    float x;
    float y;
    int64_t contact_id;
    uint32_t action;
} ProteusInputEvent;

/**
 * Version 2 event adds an SDL-clock timestamp while preserving the v1 layout.
 * Sensor events use x/y/value for their three axes, in m/s^2 for acceleration
 * and radians/second for angular velocity.
 */
typedef struct ProteusInputEventV2 {
    uint32_t type;
    int64_t device_id;
    int32_t control;
    uint32_t modifiers;
    float value;
    float x;
    float y;
    int64_t contact_id;
    uint32_t action;
    uint32_t timestamp_ms;
} ProteusInputEventV2;

#ifdef __cplusplus
}
#endif

#endif
