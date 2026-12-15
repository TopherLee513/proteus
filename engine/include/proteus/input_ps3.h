#ifndef PROTEUS_INPUT_PS3_H
#define PROTEUS_INPUT_PS3_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Stable Proteus button flags mapped from PSL1GHT io/pad.h. */
typedef enum ProteusPS3Button {
    PROTEUS_PS3_BUTTON_LEFT = 1u << 0,
    PROTEUS_PS3_BUTTON_DOWN = 1u << 1,
    PROTEUS_PS3_BUTTON_RIGHT = 1u << 2,
    PROTEUS_PS3_BUTTON_UP = 1u << 3,
    PROTEUS_PS3_BUTTON_START = 1u << 4,
    PROTEUS_PS3_BUTTON_STICK_RIGHT = 1u << 5,
    PROTEUS_PS3_BUTTON_STICK_LEFT = 1u << 6,
    PROTEUS_PS3_BUTTON_SELECT = 1u << 7,
    PROTEUS_PS3_BUTTON_SQUARE = 1u << 8,
    PROTEUS_PS3_BUTTON_CROSS = 1u << 9,
    PROTEUS_PS3_BUTTON_CIRCLE = 1u << 10,
    PROTEUS_PS3_BUTTON_TRIANGLE = 1u << 11,
    PROTEUS_PS3_BUTTON_R1 = 1u << 12,
    PROTEUS_PS3_BUTTON_L1 = 1u << 13,
    PROTEUS_PS3_BUTTON_R2 = 1u << 14,
    PROTEUS_PS3_BUTTON_L2 = 1u << 15
} ProteusPS3Button;

/** Raw cellPad sample for one controller port. Sensor fields remain SDK raw. */
typedef struct ProteusPS3InputState {
    uint32_t buttons_held;
    float left_stick_x;
    float left_stick_y;
    float right_stick_x;
    float right_stick_y;
    uint8_t pressure_right;
    uint8_t pressure_left;
    uint8_t pressure_up;
    uint8_t pressure_down;
    uint8_t pressure_triangle;
    uint8_t pressure_circle;
    uint8_t pressure_cross;
    uint8_t pressure_square;
    uint8_t pressure_l1;
    uint8_t pressure_r1;
    uint8_t pressure_l2;
    uint8_t pressure_r2;
    uint16_t sensor_x_raw;
    uint16_t sensor_y_raw;
    uint16_t sensor_z_raw;
    uint16_t sensor_g_raw;
    uint8_t sensor_available;
    uint8_t pressure_available;
    uint8_t rumble_available;
} ProteusPS3InputState;

/**
 * Read one controller port (0..6). The caller must initialize ioPad first.
 * Returns 1 for a sample, 0 when no buttons/data are available, or a negative
 * value on invalid port or SDK error. Analog sticks are normalized to [-1,1]
 * with Y positive upward; pressure values are 0..255 and SIXAXIS values retain
 * raw SDK units. Mode and rumble calls return 1 when the device lacks that
 * capability, 0 on success, and a negative value for invalid input/SDK error.
 */
int32_t proteus_ps3_input_poll(uint32_t port, ProteusPS3InputState* state);

/** Enable or disable pressure-sensitive button reporting for a port. */
int32_t proteus_ps3_input_set_pressure_mode(uint32_t port, int32_t enabled);

/** Enable or disable raw SIXAXIS sensor reporting for a port. */
int32_t proteus_ps3_input_set_sensor_mode(uint32_t port, int32_t enabled);

/** Set small motor on/off and large motor strength (0..255). */
int32_t proteus_ps3_input_set_rumble(uint32_t port, int32_t small_motor_on,
                                     uint8_t large_motor_strength);

#ifdef __cplusplus
}
#endif

#endif
