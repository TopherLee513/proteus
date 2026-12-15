#include <proteus/scene.hpp>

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
    auto root = std::make_unique<proteus::Control>("Menu");
    auto first = std::make_unique<proteus::Button>("Play");
    auto second = std::make_unique<proteus::Button>("Quit");
    auto disabled = std::make_unique<proteus::Button>("Unavailable");
    first->position = {10, 10};
    first->size = {100, 40};
    second->position = {10, 60};
    second->size = {100, 40};
    disabled->enabled = false;
    int first_presses = 0;
    int second_presses = 0;
    first->pressed = [&]() { ++first_presses; };
    second->pressed = [&]() { ++second_presses; };
    auto* first_ref = first.get();
    auto* second_ref = second.get();
    root->add_child(std::move(first));
    root->add_child(std::move(second));
    root->add_child(std::move(disabled));
    proteus::SceneTree tree(std::move(root));
    require(first_ref->focused, "SceneTree did not initially focus the first enabled button");

    ProteusInputEvent event{};
    event.type = PROTEUS_INPUT_KEY_DOWN;
    event.action = PROTEUS_ACTION_DOWN;
    require(tree.dispatch_input(event, {320, 240}), "Down action was not handled");
    require(!first_ref->focused && second_ref->focused, "Down action did not move focus");
    require(tree.dispatch_input(event, {320, 240}), "Second down action was not handled");
    require(first_ref->focused && !second_ref->focused,
        "Focus navigation did not wrap past a disabled button");
    require(tree.dispatch_input(event, {320, 240}), "Third down action was not handled");
    require(!first_ref->focused && second_ref->focused, "Focus navigation did not return to the second button");
    event.type = PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN;
    event.action = PROTEUS_ACTION_ACCEPT;
    require(tree.dispatch_input(event, {320, 240}), "Accept action was not handled");
    require(first_presses == 0 && second_presses == 1, "Accept did not activate the focused button");

    event.type = PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN;
    event.action = PROTEUS_ACTION_UP;
    require(tree.dispatch_input(event, {320, 240}), "Up action was not handled");
    require(first_ref->focused && !second_ref->focused, "Up action did not move focus");
    event.action = PROTEUS_ACTION_ACCEPT;
    require(tree.dispatch_input(event, {320, 240}), "Controller accept action was not handled");
    require(first_presses == 1, "Controller accept did not activate the focused button");

    event = {};
    event.type = PROTEUS_INPUT_MOUSE_BUTTON_DOWN;
    event.x = 20;
    event.y = 70;
    require(tree.dispatch_input(event, {320, 240}), "Mouse click was not handled");
    require(second_presses == 2, "Mouse click did not activate the hit button");

    event = {};
    event.type = PROTEUS_INPUT_TOUCH_DOWN;
    event.x = 0.05f;
    event.y = 0.08f;
    require(tree.dispatch_input(event, {320, 240}), "Touch click was not handled");
    require(first_presses == 2, "Touch click did not activate the hit button");

    ProteusInputBinding remapped{};
    remapped.event_type = PROTEUS_INPUT_KEY_DOWN;
    remapped.device_id = PROTEUS_INPUT_ANY_DEVICE;
    remapped.control = 99;
    remapped.action_id = PROTEUS_ACTION_DOWN;
    remapped.scale = 1.0f;
    event = {};
    event.type = PROTEUS_INPUT_KEY_DOWN;
    event.control = 99;
    require(tree.dispatch_input_mapped(event, {320, 240}, &remapped, 1) && second_ref->focused,
        "SceneTree did not dispatch a user-remapped navigation action");

    remapped.action_id = PROTEUS_ACTION_ACCEPT;
    require(tree.dispatch_input_mapped(event, {320, 240}, &remapped, 1) && second_presses == 3,
        "SceneTree did not dispatch a user-remapped accept action");
    return 0;
  } catch (const std::exception& error) {
    std::fprintf(stderr, "%s\n", error.what());
    return 1;
  }
}
