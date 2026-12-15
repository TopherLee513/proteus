#ifndef PROTEUS_INPUT_WIIU_H
#define PROTEUS_INPUT_WIIU_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Portable bit assignments for the retail Wii U GamePad buttons. */
typedef enum ProteusWiiUButton {
    PROTEUS_WIIU_BUTTON_A = 1u << 0,
    PROTEUS_WIIU_BUTTON_B = 1u << 1,
    PROTEUS_WIIU_BUTTON_X = 1u << 2,
    PROTEUS_WIIU_BUTTON_Y = 1u << 3,
    PROTEUS_WIIU_BUTTON_LEFT = 1u << 4,
    PROTEUS_WIIU_BUTTON_RIGHT = 1u << 5,
    PROTEUS_WIIU_BUTTON_UP = 1u << 6,
    PROTEUS_WIIU_BUTTON_DOWN = 1u << 7,
    PROTEUS_WIIU_BUTTON_ZL = 1u << 8,
    PROTEUS_WIIU_BUTTON_ZR = 1u << 9,
    PROTEUS_WIIU_BUTTON_L = 1u << 10,
    PROTEUS_WIIU_BUTTON_R = 1u << 11,
    PROTEUS_WIIU_BUTTON_PLUS = 1u << 12,
    PROTEUS_WIIU_BUTTON_MINUS = 1u << 13,
    PROTEUS_WIIU_BUTTON_HOME = 1u << 14,
    PROTEUS_WIIU_BUTTON_STICK_LEFT = 1u << 15,
    PROTEUS_WIIU_BUTTON_STICK_RIGHT = 1u << 16
} ProteusWiiUButton;

/** One VPAD channel-0 sample. Motion is converted to SI units. */
typedef struct ProteusWiiUInputState {
    uint32_t buttons_held;
    uint32_t buttons_pressed;
    uint32_t buttons_released;
    float left_stick_x;
    float left_stick_y;
    float right_stick_x;
    float right_stick_y;
    float acceleration_x_mps2;
    float acceleration_y_mps2;
    float acceleration_z_mps2;
    float angular_velocity_x_rps;
    float angular_velocity_y_rps;
    float angular_velocity_z_rps;
    uint8_t touch_active;
    uint8_t touch_validity;
    uint16_t touch_x;
    uint16_t touch_y;
    uint8_t battery_raw; /**< Raw WUT battery code; not normalized to percent. */
    uint8_t headphones_connected;
} ProteusWiiUInputState;

/**
 * Read one fresh VPAD GamePad sample into `state`.
 * Returns 1 for a sample, 0 when no sample is ready, or a negative value for
 * invalid arguments or a VPAD error. Call from an active WUT application with
 * the system VPAD service available; this adapter does not call deprecated
 * `VPADInit`. Touch coordinates are calibrated to the 854x480 GamePad space.
 */
int32_t proteus_wiiu_input_poll(ProteusWiiUInputState* state);

/**
 * Play a binary GamePad rumble pattern for 0..1000 ms. WUT quantizes the
 * duration to 120 Hz steps (about 8.33 ms); duration 0 stops active rumble.
 * This API does not provide analog rumble strength.
 */
int32_t proteus_wiiu_input_rumble(uint32_t duration_ms);

#ifdef __cplusplus
}
#endif

#endif
