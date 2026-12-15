#include "proteus/input_libogc.h"

#include <wiiuse/wpad.h>

#include <algorithm>
#include <cstring>

namespace {
float axis(ubyte value, ubyte center, ubyte minimum, ubyte maximum) {
    const float delta = static_cast<float>(value) - center;
    const float range = delta >= 0 ? static_cast<float>(maximum - center)
                                   : static_cast<float>(center - minimum);
    if (range <= 0) return 0;
    return std::max(-1.0f, std::min(1.0f, delta / range));
}

uint32_t map_wpad_buttons(uint32_t native) {
    uint32_t result = 0;
    if (native & (WPAD_BUTTON_A | WPAD_CLASSIC_BUTTON_A)) result |= PROTEUS_LIBOGC_BUTTON_A;
    if (native & (WPAD_BUTTON_B | WPAD_CLASSIC_BUTTON_B)) result |= PROTEUS_LIBOGC_BUTTON_B;
    if (native & WPAD_CLASSIC_BUTTON_X) result |= PROTEUS_LIBOGC_BUTTON_X;
    if (native & WPAD_CLASSIC_BUTTON_Y) result |= PROTEUS_LIBOGC_BUTTON_Y;
    if (native & (WPAD_BUTTON_LEFT | WPAD_CLASSIC_BUTTON_LEFT)) result |= PROTEUS_LIBOGC_BUTTON_LEFT;
    if (native & (WPAD_BUTTON_RIGHT | WPAD_CLASSIC_BUTTON_RIGHT)) result |= PROTEUS_LIBOGC_BUTTON_RIGHT;
    if (native & (WPAD_BUTTON_UP | WPAD_CLASSIC_BUTTON_UP)) result |= PROTEUS_LIBOGC_BUTTON_UP;
    if (native & (WPAD_BUTTON_DOWN | WPAD_CLASSIC_BUTTON_DOWN)) result |= PROTEUS_LIBOGC_BUTTON_DOWN;
    if (native & (WPAD_BUTTON_PLUS | WPAD_CLASSIC_BUTTON_PLUS)) result |= PROTEUS_LIBOGC_BUTTON_PLUS;
    if (native & (WPAD_BUTTON_MINUS | WPAD_CLASSIC_BUTTON_MINUS)) result |= PROTEUS_LIBOGC_BUTTON_MINUS;
    if (native & (WPAD_BUTTON_HOME | WPAD_CLASSIC_BUTTON_HOME)) result |= PROTEUS_LIBOGC_BUTTON_HOME;
    if (native & (WPAD_NUNCHUK_BUTTON_Z | WPAD_CLASSIC_BUTTON_ZL)) result |= PROTEUS_LIBOGC_BUTTON_Z;
    if (native & WPAD_CLASSIC_BUTTON_ZR) result |= PROTEUS_LIBOGC_BUTTON_ZR;
    if (native & WPAD_NUNCHUK_BUTTON_C) result |= PROTEUS_LIBOGC_BUTTON_C;
    if (native & WPAD_BUTTON_1) result |= PROTEUS_LIBOGC_BUTTON_ONE;
    if (native & WPAD_BUTTON_2) result |= PROTEUS_LIBOGC_BUTTON_TWO;
    if (native & WPAD_CLASSIC_BUTTON_FULL_L) result |= PROTEUS_LIBOGC_BUTTON_L;
    if (native & WPAD_CLASSIC_BUTTON_FULL_R) result |= PROTEUS_LIBOGC_BUTTON_R;
    return result;
}
}

extern "C" int32_t proteus_wpad_configure(int32_t enable_ir) {
    if (enable_ir != 0 && enable_ir != 1) return -1;
    const s32 format = enable_ir ? WPAD_FMT_BTNS_ACC_IR : WPAD_FMT_BTNS_ACC;
    for (int channel = 0; channel < 4; ++channel) {
        const s32 result = WPAD_SetDataFormat(channel, format);
        if (result < 0 && result != WPAD_ERR_NO_CONTROLLER) return result;
    }
    return 0;
}

extern "C" uint32_t proteus_wpad_scan(ProteusWPADState states[4]) {
    if (!states) return 0;
    std::memset(states, 0, sizeof(ProteusWPADState) * 4);
    WPAD_ScanPads();
    uint32_t connected = 0;
    for (int channel = 0; channel < 4; ++channel) {
        const WPADData* native = WPAD_Data(channel);
        if (!native || native->err != WPAD_ERR_NONE) continue;
        connected |= (1u << channel);
        ProteusWPADState& state = states[channel];
        state.channel = static_cast<uint32_t>(channel);
        state.buttons_held = map_wpad_buttons(native->btns_h);
        state.buttons_pressed = map_wpad_buttons(native->btns_d);
        state.buttons_released = map_wpad_buttons(native->btns_u);
        state.expansion_type = static_cast<uint32_t>(native->exp.type);
        state.gforce_x = native->gforce.x;
        state.gforce_y = native->gforce.y;
        state.gforce_z = native->gforce.z;
        state.roll_degrees = native->orient.roll;
        state.pitch_degrees = native->orient.pitch;
        state.yaw_degrees = native->orient.yaw;
        state.ir_valid = native->ir.valid ? 1 : 0;
        state.ir_x = native->ir.x;
        state.ir_y = native->ir.y;
        state.battery_raw = native->battery_level;
        if (native->exp.type == WPAD_EXP_NUNCHUK) {
            const joystick_t& stick = native->exp.nunchuk.js;
            state.extension_left_x = axis(stick.pos.x, stick.center.x, stick.min.x, stick.max.x);
            state.extension_left_y = -axis(stick.pos.y, stick.center.y, stick.min.y, stick.max.y);
        } else if (native->exp.type == WPAD_EXP_CLASSIC) {
            const joystick_t& left = native->exp.classic.ljs;
            const joystick_t& right = native->exp.classic.rjs;
            state.extension_left_x = axis(left.pos.x, left.center.x, left.min.x, left.max.x);
            state.extension_left_y = -axis(left.pos.y, left.center.y, left.min.y, left.max.y);
            state.extension_right_x = axis(right.pos.x, right.center.x, right.min.x, right.max.x);
            state.extension_right_y = -axis(right.pos.y, right.center.y, right.min.y, right.max.y);
            state.extension_left_trigger = native->exp.classic.l_shoulder;
            state.extension_right_trigger = native->exp.classic.r_shoulder;
        }
    }
    return connected;
}

extern "C" int32_t proteus_wpad_rumble(uint32_t channel, int32_t enabled) {
    if (channel >= 4 || (enabled != 0 && enabled != 1)) return -1;
    return WPAD_Rumble(static_cast<s32>(channel), enabled);
}
