#ifndef PROTEUS_INPUT_LIBOGC_H
#define PROTEUS_INPUT_LIBOGC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ProteusLibogcButton {
    PROTEUS_LIBOGC_BUTTON_A = 1u << 0,
    PROTEUS_LIBOGC_BUTTON_B = 1u << 1,
    PROTEUS_LIBOGC_BUTTON_X = 1u << 2,
    PROTEUS_LIBOGC_BUTTON_Y = 1u << 3,
    PROTEUS_LIBOGC_BUTTON_LEFT = 1u << 4,
    PROTEUS_LIBOGC_BUTTON_RIGHT = 1u << 5,
    PROTEUS_LIBOGC_BUTTON_UP = 1u << 6,
    PROTEUS_LIBOGC_BUTTON_DOWN = 1u << 7,
    PROTEUS_LIBOGC_BUTTON_PLUS = 1u << 8,
    PROTEUS_LIBOGC_BUTTON_MINUS = 1u << 9,
    PROTEUS_LIBOGC_BUTTON_HOME = 1u << 10,
    PROTEUS_LIBOGC_BUTTON_L = 1u << 11,
    PROTEUS_LIBOGC_BUTTON_R = 1u << 12,
    PROTEUS_LIBOGC_BUTTON_Z = 1u << 13,
    PROTEUS_LIBOGC_BUTTON_C = 1u << 14,
    PROTEUS_LIBOGC_BUTTON_ONE = 1u << 15,
    PROTEUS_LIBOGC_BUTTON_TWO = 1u << 16,
    PROTEUS_LIBOGC_BUTTON_ZR = 1u << 17,
    PROTEUS_LIBOGC_BUTTON_START = 1u << 18
} ProteusLibogcButton;

/** GameCube PAD sample. Sticks are normalized, triggers remain 0..255. */
typedef struct ProteusPADState {
    uint32_t channel;
    uint32_t buttons_held;
    uint32_t buttons_pressed;
    uint32_t buttons_released;
    float stick_x;
    float stick_y;
    float substick_x;
    float substick_y;
    uint8_t trigger_l;
    uint8_t trigger_r;
} ProteusPADState;

/**
 * Scan the four GameCube PAD channels once and fill all four states.
 * Returns a channel bitmask; channel snapshots for disconnected ports are zero.
 * The application must call PAD_Init() before using this adapter.
 */
uint32_t proteus_pad_scan(ProteusPADState states[4]);
int32_t proteus_pad_rumble(uint32_t channel, int32_t enabled);

/** Wii Remote and supported extension snapshot. `gforce_*` and `expansion_type`
 * preserve libogc values. IR coordinates follow per-channel WPAD virtual res. */
typedef struct ProteusWPADState {
    uint32_t channel;
    uint32_t buttons_held;
    uint32_t buttons_pressed;
    uint32_t buttons_released;
    uint32_t expansion_type;
    float extension_left_x;
    float extension_left_y;
    float extension_right_x;
    float extension_right_y;
    float extension_left_trigger;
    float extension_right_trigger;
    float gforce_x;
    float gforce_y;
    float gforce_z;
    float roll_degrees;
    float pitch_degrees;
    float yaw_degrees;
    uint8_t ir_valid;
    float ir_x;
    float ir_y;
    uint8_t battery_raw;
} ProteusWPADState;

/** Configure requested WPAD data; call after WPAD_Init(). */
int32_t proteus_wpad_configure(int32_t enable_ir);
/** Scan all four Wii Remote channels once; return a channel bitmask. */
uint32_t proteus_wpad_scan(ProteusWPADState states[4]);
int32_t proteus_wpad_rumble(uint32_t channel, int32_t enabled);

#ifdef __cplusplus
}
#endif

#endif
