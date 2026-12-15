#include "proteus/input_wiiu.h"

#include <vpad/input.h>

#include <cstring>

namespace {
struct ButtonPair {
    uint32_t native;
    uint32_t portable;
};

constexpr ButtonPair kButtons[] = {
    {VPAD_BUTTON_A, PROTEUS_WIIU_BUTTON_A},
    {VPAD_BUTTON_B, PROTEUS_WIIU_BUTTON_B},
    {VPAD_BUTTON_X, PROTEUS_WIIU_BUTTON_X},
    {VPAD_BUTTON_Y, PROTEUS_WIIU_BUTTON_Y},
    {VPAD_BUTTON_LEFT, PROTEUS_WIIU_BUTTON_LEFT},
    {VPAD_BUTTON_RIGHT, PROTEUS_WIIU_BUTTON_RIGHT},
    {VPAD_BUTTON_UP, PROTEUS_WIIU_BUTTON_UP},
    {VPAD_BUTTON_DOWN, PROTEUS_WIIU_BUTTON_DOWN},
    {VPAD_BUTTON_ZL, PROTEUS_WIIU_BUTTON_ZL},
    {VPAD_BUTTON_ZR, PROTEUS_WIIU_BUTTON_ZR},
    {VPAD_BUTTON_L, PROTEUS_WIIU_BUTTON_L},
    {VPAD_BUTTON_R, PROTEUS_WIIU_BUTTON_R},
    {VPAD_BUTTON_PLUS, PROTEUS_WIIU_BUTTON_PLUS},
    {VPAD_BUTTON_MINUS, PROTEUS_WIIU_BUTTON_MINUS},
    {VPAD_BUTTON_HOME, PROTEUS_WIIU_BUTTON_HOME},
    {VPAD_BUTTON_STICK_L, PROTEUS_WIIU_BUTTON_STICK_LEFT},
    {VPAD_BUTTON_STICK_R, PROTEUS_WIIU_BUTTON_STICK_RIGHT},
};

uint32_t map_buttons(uint32_t native) {
    uint32_t portable = 0;
    for (const ButtonPair& button : kButtons)
        if (native & button.native) portable |= button.portable;
    return portable;
}
}

extern "C" int32_t proteus_wiiu_input_poll(ProteusWiiUInputState* state) {
    if (!state) return -1;
    VPADStatus native{};
    VPADReadError error = VPAD_READ_SUCCESS;
    const int32_t count = VPADRead(VPAD_CHAN_0, &native, 1, &error);
    if (count <= 0) {
        if (error == VPAD_READ_NO_SAMPLES) return 0;
        return static_cast<int32_t>(error);
    }

    ProteusWiiUInputState next{};
    next.buttons_held = map_buttons(native.hold);
    next.buttons_pressed = map_buttons(native.trigger);
    next.buttons_released = map_buttons(native.release);
    next.left_stick_x = native.leftStick.x;
    next.left_stick_y = native.leftStick.y;
    next.right_stick_x = native.rightStick.x;
    next.right_stick_y = native.rightStick.y;
    constexpr float kGravity = 9.80665f;
    constexpr float kDegreesToRadians = 0.01745329251994329577f;
    next.acceleration_x_mps2 = native.accelerometer.acc.x * kGravity;
    next.acceleration_y_mps2 = native.accelerometer.acc.y * kGravity;
    next.acceleration_z_mps2 = native.accelerometer.acc.z * kGravity;
    next.angular_velocity_x_rps = native.gyro.x * 360.0f * kDegreesToRadians;
    next.angular_velocity_y_rps = native.gyro.y * 360.0f * kDegreesToRadians;
    next.angular_velocity_z_rps = native.gyro.z * 360.0f * kDegreesToRadians;

    VPADTouchData touch{};
    VPADGetTPCalibratedPointEx(VPAD_CHAN_0, VPAD_TP_854X480, &touch, &native.tpFiltered1);
    next.touch_active = touch.touched != 0;
    next.touch_validity = static_cast<uint8_t>(touch.validity);
    next.touch_x = touch.x;
    next.touch_y = touch.y;
    next.battery_raw = native.battery;
    next.headphones_connected = native.usingHeadphones ? 1 : 0;
    *state = next;
    return 1;
}

extern "C" int32_t proteus_wiiu_input_rumble(uint32_t duration_ms) {
    if (duration_ms > 1000) return -1;
    if (duration_ms == 0) {
        VPADStopMotor(VPAD_CHAN_0);
        return 0;
    }
    const uint32_t steps = (duration_ms * 120 + 999) / 1000;
    uint8_t pattern[15];
    std::memset(pattern, 0xFF, sizeof(pattern));
    return VPADControlMotor(VPAD_CHAN_0, pattern, static_cast<uint8_t>(steps));
}
