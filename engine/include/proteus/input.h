#ifndef PROTEUS_INPUT_H
#define PROTEUS_INPUT_H

#include <stdint.h>
#include <stddef.h>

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

/** Action-map wildcard values for device_id and control. */
#define PROTEUS_INPUT_ANY_DEVICE INT64_C(-1)
#define PROTEUS_INPUT_ANY_CONTROL INT32_C(-1)
#define PROTEUS_INPUT_BINDING_INVERT UINT32_C(1)
#define PROTEUS_INPUT_MAX_BINDINGS UINT32_C(4096)

typedef enum ProteusInputMapResult {
    PROTEUS_INPUT_MAP_ERROR = -1,
    PROTEUS_INPUT_MAP_NO_MATCH = 0,
    PROTEUS_INPUT_MAP_MATCH = 1
} ProteusInputMapResult;

/** One ordered binding. `modifiers` must exactly match the event modifiers. */
typedef struct ProteusInputBinding {
    uint32_t event_type;
    int64_t device_id;
    int32_t control;
    uint32_t modifiers;
    uint32_t action_id;
    float dead_zone; /**< Normalized axis dead zone in [0, 1); use 0 for buttons. */
    float scale; /**< Finite multiplier with absolute value at most 16; use 1 for neutral. */
    uint32_t flags;
} ProteusInputBinding;

/**
 * Portable event payload with a semantic `action` value. The platform adapter
 * defines `control`; SDL uses scancodes, mouse/controller buttons, and axes,
 * while native adapters may use their documented control IDs. Controller axis
 * `value` is normalized to [-1, 1]; mouse coordinates are logical pixels and
 * touch coordinates are normalized to [0, 1]. SDL device IDs are session-local
 * instance IDs, stable from add through remove. Native adapters document their
 * own device IDs. SDL touch events use `device_id` for the touch ID and
 * `contact_id` for the finger ID.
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

/**
 * Resolve one event against an ordered binding array. The first matching
 * binding wins. Axis values are dead-zoned, rescaled to the remaining range,
 * optionally inverted, then multiplied by scale. Down/up events yield 1/0.
 * Returns ERROR for invalid arguments or malformed bindings, NO_MATCH when no
 * binding activates, or MATCH with action_id_out/value_out populated.
 */
ProteusInputMapResult proteus_input_action_map_evaluate(
    const ProteusInputBinding* bindings, size_t binding_count,
    const ProteusInputEvent* event, uint32_t* action_id_out, float* value_out);

#ifdef __cplusplus
}
#endif

#endif
