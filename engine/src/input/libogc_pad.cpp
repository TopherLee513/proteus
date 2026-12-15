#include "proteus/input_libogc.h"

#include <ogc/pad.h>

#include <algorithm>
#include <cstring>

namespace {
float axis(s8 value) {
    return std::max(-1.0f, static_cast<float>(value) / 127.0f);
}

uint32_t map_pad_buttons(u16 native) {
    uint32_t result = 0;
    if (native & PAD_BUTTON_A) result |= PROTEUS_LIBOGC_BUTTON_A;
    if (native & PAD_BUTTON_B) result |= PROTEUS_LIBOGC_BUTTON_B;
    if (native & PAD_BUTTON_X) result |= PROTEUS_LIBOGC_BUTTON_X;
    if (native & PAD_BUTTON_Y) result |= PROTEUS_LIBOGC_BUTTON_Y;
    if (native & PAD_BUTTON_LEFT) result |= PROTEUS_LIBOGC_BUTTON_LEFT;
    if (native & PAD_BUTTON_RIGHT) result |= PROTEUS_LIBOGC_BUTTON_RIGHT;
    if (native & PAD_BUTTON_UP) result |= PROTEUS_LIBOGC_BUTTON_UP;
    if (native & PAD_BUTTON_DOWN) result |= PROTEUS_LIBOGC_BUTTON_DOWN;
    if (native & PAD_BUTTON_MENU) result |= PROTEUS_LIBOGC_BUTTON_START;
    if (native & PAD_TRIGGER_L) result |= PROTEUS_LIBOGC_BUTTON_L;
    if (native & PAD_TRIGGER_R) result |= PROTEUS_LIBOGC_BUTTON_R;
    if (native & PAD_TRIGGER_Z) result |= PROTEUS_LIBOGC_BUTTON_Z;
    return result;
}
}

extern "C" uint32_t proteus_pad_scan(ProteusPADState states[4]) {
    if (!states) return 0;
    std::memset(states, 0, sizeof(ProteusPADState) * PAD_CHANMAX);
    const u32 connected = PAD_ScanPads();
    for (int channel = 0; channel < PAD_CHANMAX; ++channel) {
        if ((connected & (PAD_CHAN0_BIT >> channel)) == 0) continue;
        ProteusPADState& state = states[channel];
        state.channel = static_cast<uint32_t>(channel);
        state.buttons_held = map_pad_buttons(PAD_ButtonsHeld(channel));
        state.buttons_pressed = map_pad_buttons(PAD_ButtonsDown(channel));
        state.buttons_released = map_pad_buttons(PAD_ButtonsUp(channel));
        state.stick_x = axis(PAD_StickX(channel));
        state.stick_y = -axis(PAD_StickY(channel));
        state.substick_x = axis(PAD_SubStickX(channel));
        state.substick_y = -axis(PAD_SubStickY(channel));
        state.trigger_l = PAD_TriggerL(channel);
        state.trigger_r = PAD_TriggerR(channel);
    }
    return connected;
}

extern "C" int32_t proteus_pad_rumble(uint32_t channel, int32_t enabled) {
    if (channel >= PAD_CHANMAX || (enabled != 0 && enabled != 1)) return -1;
    PAD_ControlMotor(static_cast<s32>(channel), enabled ? PAD_MOTOR_RUMBLE : PAD_MOTOR_STOP);
    return 0;
}
