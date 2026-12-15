#include <proteus/input_wiiu_scene.hpp>

#include <cstdio>
#include <memory>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
}

int main() {
    try {
        auto root = std::make_unique<proteus::Control>("Root");
        auto primary = std::make_unique<proteus::Button>("Primary");
        primary->size = {80, 40};
        auto viewport = std::make_unique<proteus::WiiUGamePadViewport>("GamePad");
        auto secondary = std::make_unique<proteus::Button>("TouchTarget");
        secondary->position = {10, 10};
        secondary->size = {60, 40};
        auto* primary_ref = primary.get();
        auto* secondary_ref = secondary.get();
        int primary_presses = 0;
        int secondary_presses = 0;
        primary->pressed = [&]() { ++primary_presses; };
        secondary->pressed = [&]() { ++secondary_presses; };
        viewport->add_child(std::move(secondary));
        root->add_child(std::move(primary));
        root->add_child(std::move(viewport));
        proteus::SceneTree scene(std::move(root));
        proteus::WiiUSceneInputRouter router;
        ProteusWiiUInputState sample{};

        sample.buttons_pressed = PROTEUS_WIIU_BUTTON_A;
        require(router.dispatch(sample, scene, {640, 480}, {854, 480}) && primary_presses == 1,
            "VPAD A did not activate the primary display by default");
        require(primary_ref->focused && !secondary_ref->focused,
            "Primary VPAD input changed GamePad focus");

        sample.buttons_pressed = PROTEUS_WIIU_BUTTON_A;
        require(router.dispatch(sample, scene, {640, 480}, {854, 480}, nullptr, 0,
                                proteus::SceneDisplayTarget::WiiUGamePad,
                                proteus::SceneDisplayTarget::WiiUGamePad) &&
                secondary_presses == 1 && secondary_ref->focused,
            "VPAD A did not activate a button on its explicitly selected display");

        ProteusInputBinding binding{};
        binding.event_type = PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN;
        binding.device_id = PROTEUS_INPUT_ANY_DEVICE;
        binding.control = PROTEUS_WIIU_BUTTON_X;
        binding.action_id = PROTEUS_ACTION_ACCEPT;
        binding.scale = 1.0f;
        sample.buttons_pressed = PROTEUS_WIIU_BUTTON_X;
        require(router.dispatch(sample, scene, {640, 480}, {854, 480}, &binding, 1) &&
                primary_presses == 2,
            "Custom action binding did not override VPAD button defaults");

        sample = {};
        sample.touch_active = 1;
        sample.touch_x = 20;
        sample.touch_y = 20;
        require(router.dispatch(sample, scene, {640, 480}, {854, 480}) && secondary_presses == 2,
            "Calibrated GamePad touch did not activate a secondary-display button");
        require(!router.dispatch(sample, scene, {640, 480}, {854, 480}) && secondary_presses == 2,
            "One continuous touch dispatched repeated touch-down events");
        sample.touch_validity = 1;
        require(!router.dispatch(sample, scene, {640, 480}, {854, 480}) && secondary_presses == 2,
            "Invalid touch coordinates activated a GamePad control");
        sample = {};
        require(!router.dispatch(sample, scene, {640, 480}, {854, 480}),
            "An empty VPAD sample unexpectedly activated UI");
        sample.touch_active = 1;
        sample.touch_x = 20;
        sample.touch_y = 20;
        require(router.dispatch(sample, scene, {640, 480}, {854, 480}) && secondary_presses == 3,
            "Touch router did not re-arm after the previous contact ended");
        return 0;
    } catch (const std::exception& exception) {
        std::fprintf(stderr, "%s\n", exception.what());
        return 1;
    }
}
