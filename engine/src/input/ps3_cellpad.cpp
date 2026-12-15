#include "proteus/input_ps3.h"

#include <io/pad.h>

#include <algorithm>

namespace {
bool valid_port(uint32_t port) { return port < MAX_PORT_NUM; }

float normalize_axis(unsigned int value) {
    const float axis = (static_cast<int>(value & 0xFFu) - 128) / 127.0f;
    return std::max(-1.0f, std::min(1.0f, axis));
}

uint32_t map_buttons(const padData& data) {
    uint32_t result = 0;
    if (data.BTN_LEFT) result |= PROTEUS_PS3_BUTTON_LEFT;
    if (data.BTN_DOWN) result |= PROTEUS_PS3_BUTTON_DOWN;
    if (data.BTN_RIGHT) result |= PROTEUS_PS3_BUTTON_RIGHT;
    if (data.BTN_UP) result |= PROTEUS_PS3_BUTTON_UP;
    if (data.BTN_START) result |= PROTEUS_PS3_BUTTON_START;
    if (data.BTN_R3) result |= PROTEUS_PS3_BUTTON_STICK_RIGHT;
    if (data.BTN_L3) result |= PROTEUS_PS3_BUTTON_STICK_LEFT;
    if (data.BTN_SELECT) result |= PROTEUS_PS3_BUTTON_SELECT;
    if (data.BTN_SQUARE) result |= PROTEUS_PS3_BUTTON_SQUARE;
    if (data.BTN_CROSS) result |= PROTEUS_PS3_BUTTON_CROSS;
    if (data.BTN_CIRCLE) result |= PROTEUS_PS3_BUTTON_CIRCLE;
    if (data.BTN_TRIANGLE) result |= PROTEUS_PS3_BUTTON_TRIANGLE;
    if (data.BTN_R1) result |= PROTEUS_PS3_BUTTON_R1;
    if (data.BTN_L1) result |= PROTEUS_PS3_BUTTON_L1;
    if (data.BTN_R2) result |= PROTEUS_PS3_BUTTON_R2;
    if (data.BTN_L2) result |= PROTEUS_PS3_BUTTON_L2;
    return result;
}

int32_t sdk_result(s32 result) { return result == 0 ? 0 : (result < 0 ? result : -result); }

int32_t get_capabilities(uint32_t port, padCapabilityInfo* capabilities) {
    return sdk_result(ioPadGetCapabilityInfo(port, capabilities));
}
}

extern "C" int32_t proteus_ps3_input_poll(uint32_t port, ProteusPS3InputState* state) {
    if (!state || !valid_port(port)) return -1;
    padData native{};
    const s32 result = ioPadGetData(port, &native);
    if (result != 0) return sdk_result(result);
    if (native.len <= 0) return 0;

    padCapabilityInfo capabilities{};
    ProteusPS3InputState next{};
    next.buttons_held = map_buttons(native);
    next.left_stick_x = normalize_axis(native.ANA_L_H);
    next.left_stick_y = -normalize_axis(native.ANA_L_V);
    next.right_stick_x = normalize_axis(native.ANA_R_H);
    next.right_stick_y = -normalize_axis(native.ANA_R_V);
    next.pressure_right = static_cast<uint8_t>(native.PRE_RIGHT);
    next.pressure_left = static_cast<uint8_t>(native.PRE_LEFT);
    next.pressure_up = static_cast<uint8_t>(native.PRE_UP);
    next.pressure_down = static_cast<uint8_t>(native.PRE_DOWN);
    next.pressure_triangle = static_cast<uint8_t>(native.PRE_TRIANGLE);
    next.pressure_circle = static_cast<uint8_t>(native.PRE_CIRCLE);
    next.pressure_cross = static_cast<uint8_t>(native.PRE_CROSS);
    next.pressure_square = static_cast<uint8_t>(native.PRE_SQUARE);
    next.pressure_l1 = static_cast<uint8_t>(native.PRE_L1);
    next.pressure_r1 = static_cast<uint8_t>(native.PRE_R1);
    next.pressure_l2 = static_cast<uint8_t>(native.PRE_L2);
    next.pressure_r2 = static_cast<uint8_t>(native.PRE_R2);
    next.sensor_x_raw = static_cast<uint16_t>(native.SENSOR_X);
    next.sensor_y_raw = static_cast<uint16_t>(native.SENSOR_Y);
    next.sensor_z_raw = static_cast<uint16_t>(native.SENSOR_Z);
    next.sensor_g_raw = static_cast<uint16_t>(native.SENSOR_G);
    const int32_t capability_result = get_capabilities(port, &capabilities);
    if (capability_result != 0) return capability_result;
    next.pressure_available = capabilities.has_pressure ? 1 : 0;
    next.sensor_available = capabilities.has_sensors ? 1 : 0;
    next.rumble_available = capabilities.has_vibrate ? 1 : 0;
    *state = next;
    return 1;
}

extern "C" int32_t proteus_ps3_input_set_pressure_mode(uint32_t port, int32_t enabled) {
    if (!valid_port(port) || (enabled != 0 && enabled != 1)) return -1;
    padCapabilityInfo capabilities{};
    const int32_t result = get_capabilities(port, &capabilities);
    if (result != 0) return result;
    if (!capabilities.has_pressure) return 1;
    return sdk_result(ioPadSetPressMode(port, enabled ? PAD_PRESS_MODE_ON : PAD_PRESS_MODE_OFF));
}

extern "C" int32_t proteus_ps3_input_set_sensor_mode(uint32_t port, int32_t enabled) {
    if (!valid_port(port) || (enabled != 0 && enabled != 1)) return -1;
    padCapabilityInfo capabilities{};
    const int32_t result = get_capabilities(port, &capabilities);
    if (result != 0) return result;
    if (!capabilities.has_sensors) return 1;
    return sdk_result(ioPadSetSensorMode(port, enabled ? PAD_SENSOR_MODE_ON : PAD_SENSOR_MODE_OFF));
}

extern "C" int32_t proteus_ps3_input_set_rumble(uint32_t port, int32_t small_motor_on,
                                                 uint8_t large_motor_strength) {
    if (!valid_port(port) || (small_motor_on != 0 && small_motor_on != 1)) return -1;
    padCapabilityInfo capabilities{};
    const int32_t result = get_capabilities(port, &capabilities);
    if (result != 0) return result;
    if (!capabilities.has_vibrate) return 1;
    padActParam actuators{};
    actuators.small_motor = small_motor_on ? 1 : 0;
    actuators.large_motor = large_motor_strength;
    return sdk_result(static_cast<s32>(ioPadSetActDirect(port, &actuators)));
}
