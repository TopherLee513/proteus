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
    proteus::Signal<int> test_signal;
    int first_signal_calls = 0;
    int second_signal_calls = 0;
    proteus::Signal<int>::Connection second_connection = 0;
    test_signal.connect([&](int value) {
        first_signal_calls += value;
        test_signal.disconnect(second_connection);
    });
    second_connection = test_signal.connect([&](int value) { second_signal_calls += value; });
    test_signal.emit(1);
    test_signal.emit(1);
    require(first_signal_calls == 2 && second_signal_calls == 1 &&
            !test_signal.disconnect(second_connection),
            "Typed Signal did not snapshot dispatch or disconnect by connection ID");

    auto path_root = std::make_unique<proteus::Node>("Main");
    auto left_branch = std::make_unique<proteus::Node>("Left");
    auto right_branch = std::make_unique<proteus::Node>("Right");
    auto path_leaf = std::make_unique<proteus::Node>("Leaf");
    auto* left_branch_ref = left_branch.get();
    auto* path_leaf_ref = path_leaf.get();
    right_branch->add_child(std::move(path_leaf));
    path_root->add_child(std::move(left_branch));
    path_root->add_child(std::move(right_branch));
    proteus::SceneTree path_tree(std::move(path_root));
    require(path_tree.get_node(proteus::NodePath("Right/Leaf")) == path_leaf_ref &&
            left_branch_ref->get_node(proteus::NodePath("../Right/Leaf")) == path_leaf_ref &&
            path_tree.get_node(proteus::NodePath("/root/Main/Right/Leaf")) == path_leaf_ref &&
            !path_tree.get_node(proteus::NodePath("Missing")),
            "Scene NodePath lookup failed for relative, parent-relative, absolute, or missing paths");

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

    auto text_root = std::make_unique<proteus::Control>("TextForm");
    auto text_entry = std::make_unique<proteus::LineEdit>("PlayerName");
    text_entry->position = {20, 24};
    text_entry->size = {240, 40};
    text_entry->max_length = 2;
    int changed = 0;
    int submitted = 0;
    std::string submitted_value;
    text_entry->text_changed = [&](const std::string&) { ++changed; };
    text_entry->text_submitted = [&](const std::string& value) {
        ++submitted;
        submitted_value = value;
    };
    auto* text_entry_ref = text_entry.get();
    text_root->add_child(std::move(text_entry));
    proteus::SceneTree text_tree(std::move(text_root));
    require(text_tree.pointer_down({30, 30}, {640, 480}) && text_tree.has_text_focus() &&
            text_entry_ref->focused, "Pointer click did not focus LineEdit");
    require(text_tree.text_input("A\xC3\xA9Z") && text_entry_ref->text == "A\xC3\xA9" && changed == 1,
            "LineEdit UTF-8 input or maximum character count failed");
    require(text_tree.text_backspace() && text_entry_ref->text == "A" && changed == 2,
            "LineEdit backspace did not remove one UTF-8 character");
    ProteusInputEvent submit{};
    submit.type = PROTEUS_INPUT_KEY_DOWN;
    submit.action = PROTEUS_ACTION_ACCEPT;
    require(text_tree.dispatch_input(submit, {640, 480}) && submitted == 1 && submitted_value == "A",
            "Accept action did not submit the focused LineEdit text");

    auto editing_root = std::make_unique<proteus::Control>("EditingForm");
    auto editing_field = std::make_unique<proteus::LineEdit>("EditingField");
    editing_field->text = "A\xC3\xA9Z";
    editing_field->max_length = 4;
    auto* editing_field_ref = editing_field.get();
    editing_root->add_child(std::move(editing_field));
    proteus::SceneTree editing_tree(std::move(editing_root));
    require(editing_tree.focus_next_text_control() && editing_field_ref->cursor_position == 3,
            "Focusing populated LineEdit did not place the caret at the end");
    require(editing_tree.text_move_cursor_to_boundary(false) && editing_tree.text_move_cursor(2) &&
            editing_tree.text_move_cursor(1, true) && editing_field_ref->selection_active,
            "UTF-8 cursor movement or shift-selection failed");
    require(editing_tree.text_input("X") && editing_field_ref->text == "A\xC3\xA9X" &&
            !editing_field_ref->selection_active,
            "Text input did not replace the selected UTF-8 code point");
    require(editing_tree.text_backspace() && editing_field_ref->text == "A\xC3\xA9" &&
            editing_tree.text_move_cursor_to_boundary(false) && editing_tree.text_delete_forward() &&
            editing_field_ref->text == "\xC3\xA9",
            "Backspace/Delete did not remove the correct UTF-8 code points");
    require(editing_tree.text_select_all() && editing_tree.text_input("ok") &&
            editing_field_ref->text == "ok", "Select-all replacement failed");

    auto focus_root = std::make_unique<proteus::Control>("FocusForm");
    auto first_edit = std::make_unique<proteus::LineEdit>("First");
    auto disabled_edit = std::make_unique<proteus::LineEdit>("Disabled");
    auto hidden_edit = std::make_unique<proteus::LineEdit>("Hidden");
    auto last_edit = std::make_unique<proteus::LineEdit>("Last");
    auto focus_gamepad_view = std::make_unique<proteus::WiiUGamePadViewport>("GamePad");
    auto gamepad_edit = std::make_unique<proteus::LineEdit>("GamePadEdit");
    disabled_edit->enabled = false;
    hidden_edit->visible = false;
    auto* first_edit_ref = first_edit.get();
    auto* last_edit_ref = last_edit.get();
    auto* gamepad_edit_ref = gamepad_edit.get();
    focus_gamepad_view->add_child(std::move(gamepad_edit));
    focus_root->add_child(std::move(first_edit));
    focus_root->add_child(std::move(disabled_edit));
    focus_root->add_child(std::move(hidden_edit));
    focus_root->add_child(std::move(last_edit));
    focus_root->add_child(std::move(focus_gamepad_view));
    proteus::SceneTree focus_tree(std::move(focus_root));
    require(focus_tree.focus_next_text_control() && first_edit_ref->focused &&
            focus_tree.has_text_focus(), "Forward focus did not select the first editable control");
    require(focus_tree.focus_next_text_control() && last_edit_ref->focused && !first_edit_ref->focused,
            "Forward focus did not skip hidden and disabled controls");
    require(focus_tree.focus_next_text_control() && first_edit_ref->focused && !last_edit_ref->focused,
            "Forward focus did not wrap to the first control");
    require(focus_tree.focus_next_text_control(proteus::SceneDisplayTarget::Primary, true) &&
            last_edit_ref->focused && !first_edit_ref->focused,
            "Backward focus did not wrap to the final control");
    require(focus_tree.focus_next_text_control(proteus::SceneDisplayTarget::WiiUGamePad) &&
            gamepad_edit_ref->focused && !last_edit_ref->focused,
            "GamePad focus traversal selected a primary-display control");

    auto mixed_root = std::make_unique<proteus::Control>("MixedFocusForm");
    auto play_button = std::make_unique<proteus::Button>("Play");
    auto name_edit = std::make_unique<proteus::LineEdit>("PlayerName");
    auto quit_button = std::make_unique<proteus::Button>("Quit");
    play_button->position = {0, 0};
    play_button->size = {80, 30};
    name_edit->position = {0, 40};
    name_edit->size = {180, 30};
    quit_button->position = {0, 80};
    quit_button->size = {80, 30};
    int quit_presses = 0;
    int name_submissions = 0;
    quit_button->pressed = [&]() { ++quit_presses; };
    name_edit->text_submitted = [&](const std::string&) { ++name_submissions; };
    auto* play_button_ref = play_button.get();
    auto* name_edit_ref = name_edit.get();
    auto* quit_button_ref = quit_button.get();
    mixed_root->add_child(std::move(play_button));
    mixed_root->add_child(std::move(name_edit));
    mixed_root->add_child(std::move(quit_button));
    proteus::SceneTree mixed_tree(std::move(mixed_root));
    require(play_button_ref->focused, "Mixed form did not focus its first button");
    ProteusInputEvent mixed_event{};
    mixed_event.type = PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN;
    mixed_event.action = PROTEUS_ACTION_DOWN;
    require(mixed_tree.dispatch_input(mixed_event, {640, 480}) && name_edit_ref->focused &&
            !play_button_ref->focused,
            "Controller navigation did not move from Button to LineEdit");
    mixed_event.action = PROTEUS_ACTION_ACCEPT;
    require(mixed_tree.dispatch_input(mixed_event, {640, 480}) && name_submissions == 1,
            "Controller accept did not submit the focused LineEdit");
    mixed_event.action = PROTEUS_ACTION_DOWN;
    require(mixed_tree.dispatch_input(mixed_event, {640, 480}) && quit_button_ref->focused &&
            !name_edit_ref->focused,
            "Controller navigation did not move from LineEdit to Button");
    mixed_event.action = PROTEUS_ACTION_ACCEPT;
    require(mixed_tree.dispatch_input(mixed_event, {640, 480}) && quit_presses == 1,
            "Controller accept did not activate the focused Button");
    require(mixed_tree.pointer_down({10, 10}, {640, 480}) && play_button_ref->focused &&
            !quit_button_ref->focused,
            "Pointer activation did not move keyboard focus to the clicked Button");
    mixed_event.action = PROTEUS_ACTION_DOWN;
    require(mixed_tree.dispatch_input(mixed_event, {640, 480}) && name_edit_ref->focused &&
            !play_button_ref->focused,
            "Controller traversal did not continue from pointer-selected Button to LineEdit");

    auto removal_root = std::make_unique<proteus::Control>("RemovalForm");
    auto transient_edit = std::make_unique<proteus::LineEdit>("Transient");
    transient_edit->size = {160, 36};
    auto* removal_root_ref = removal_root.get();
    auto* transient_edit_ref = transient_edit.get();
    std::string callback_value;
    transient_edit->text_changed = [&](const std::string& value) {
        callback_value = value;
        auto removed = removal_root_ref->remove_child(transient_edit_ref);
        (void)removed;
    };
    removal_root->add_child(std::move(transient_edit));
    proteus::SceneTree removal_tree(std::move(removal_root));
    require(removal_tree.pointer_down({2, 2}, {320, 200}) && removal_tree.text_input("x") &&
            callback_value == "x" && !removal_tree.has_text_focus(),
            "LineEdit change callback could not remove its source safely");

    auto multi_display_root = std::make_unique<proteus::Control>("Root");
    auto main_button = std::make_unique<proteus::Button>("Main");
    auto gamepad_view = std::make_unique<proteus::WiiUGamePadViewport>("DRC");
    auto gamepad_button = std::make_unique<proteus::Button>("Inventory");
    main_button->size = {80, 32};
    gamepad_button->position = {10, 12};
    gamepad_button->size = {60, 30};
    int main_display_presses = 0;
    int gamepad_presses = 0;
    main_button->pressed = [&]() { ++main_display_presses; };
    gamepad_button->pressed = [&]() { ++gamepad_presses; };
    auto* main_button_ref = main_button.get();
    auto* gamepad_button_ref = gamepad_button.get();
    gamepad_view->add_child(std::move(gamepad_button));
    multi_display_root->add_child(std::move(main_button));
    multi_display_root->add_child(std::move(gamepad_view));
    proteus::SceneTree multi_display_tree(std::move(multi_display_root));
    require(main_button_ref->focused && !gamepad_button_ref->focused,
        "Primary display focus included a GamePad button");

    event = {};
    event.type = PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN;
    event.action = PROTEUS_ACTION_ACCEPT;
    require(multi_display_tree.dispatch_input(event, {640, 480}) && main_display_presses == 1 &&
            gamepad_presses == 0,
        "Primary display input activated a GamePad-only button");
    require(multi_display_tree.dispatch_input_for_display(
                event, {854, 480}, proteus::SceneDisplayTarget::WiiUGamePad) &&
            gamepad_presses == 1 && gamepad_button_ref->focused,
        "GamePad display input did not activate its own focused button");
    event.type = PROTEUS_INPUT_MOUSE_BUTTON_DOWN;
    event.x = 15;
    event.y = 18;
    require(multi_display_tree.dispatch_input_for_display(
                event, {854, 480}, proteus::SceneDisplayTarget::WiiUGamePad) &&
            gamepad_presses == 2 && main_display_presses == 1,
        "GamePad pointer input leaked to the primary display subtree");
    ProteusInputBinding gamepad_remap{};
    gamepad_remap.event_type = PROTEUS_INPUT_KEY_DOWN;
    gamepad_remap.device_id = PROTEUS_INPUT_ANY_DEVICE;
    gamepad_remap.control = 101;
    gamepad_remap.action_id = PROTEUS_ACTION_ACCEPT;
    gamepad_remap.scale = 1.0f;
    event = {};
    event.type = PROTEUS_INPUT_KEY_DOWN;
    event.control = 101;
    require(multi_display_tree.dispatch_input_mapped_for_display(
                event, {854, 480}, &gamepad_remap, 1,
                proteus::SceneDisplayTarget::WiiUGamePad) && gamepad_presses == 3,
        "Mapped input was not routed to the GamePad subtree");

    auto checkbox_root = std::make_unique<proteus::Control>("Options");
    auto checkbox = std::make_unique<proteus::CheckBox>("Music");
    checkbox->position = {10, 10};
    checkbox->size = {180, 32};
    auto* checkbox_ref = checkbox.get();
    int toggles = 0;
    int checkbox_presses = 0;
    bool last_checked = false;
    checkbox_ref->toggled.connect([&](bool value) { ++toggles; last_checked = value; });
    checkbox_ref->pressed = [&]() { ++checkbox_presses; };
    checkbox_root->add_child(std::move(checkbox));
    proteus::SceneTree checkbox_tree(std::move(checkbox_root));
    event = {};
    event.type = PROTEUS_INPUT_MOUSE_BUTTON_DOWN;
    event.x = 18;
    event.y = 18;
    require(checkbox_tree.dispatch_input(event, {320, 240}) && checkbox_ref->checked &&
            toggles == 1 && last_checked && checkbox_presses == 1,
        "CheckBox pointer activation did not toggle and emit pressed/state signals");
    event = {};
    event.type = PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN;
    event.action = PROTEUS_ACTION_ACCEPT;
    require(checkbox_tree.dispatch_input(event, {320, 240}) && !checkbox_ref->checked &&
            toggles == 2 && !last_checked && checkbox_presses == 2,
        "Focused CheckBox accept action did not toggle and emit pressed/state signals");
    checkbox_ref->set_checked(false);
    require(toggles == 2, "Setting CheckBox to its current value emitted a duplicate toggle");

    auto tabs_root = std::make_unique<proteus::Control>("Root");
    tabs_root->size = {200, 120};
    auto tabs = std::make_unique<proteus::TabContainer>("Pages");
    tabs->size = {200, 120};
    tabs->tab_bar_height = 24;
    auto first_page = std::make_unique<proteus::Control>("First");
    auto first_page_button = std::make_unique<proteus::Button>("FirstAction");
    first_page_button->position = {10, 40};
    first_page_button->size = {80, 32};
    auto second_page = std::make_unique<proteus::Control>("Second");
    auto second_page_button = std::make_unique<proteus::Button>("SecondAction");
    second_page_button->position = {110, 40};
    second_page_button->size = {80, 32};
    int page_one_presses = 0;
    int page_two_presses = 0;
    first_page_button->pressed = [&]() { ++page_one_presses; };
    second_page_button->pressed = [&]() { ++page_two_presses; };
    auto* first_page_button_ref = first_page_button.get();
    auto* second_page_button_ref = second_page_button.get();
    first_page->add_child(std::move(first_page_button));
    second_page->add_child(std::move(second_page_button));
    tabs->add_child(std::move(first_page));
    tabs->add_child(std::move(second_page));
    auto* tabs_ref = tabs.get();
    tabs_root->add_child(std::move(tabs));
    proteus::SceneTree tabs_tree(std::move(tabs_root));
    int changed_tabs = 0;
    tabs_ref->tab_changed.connect([&](std::size_t) { ++changed_tabs; });
    require(first_page_button_ref->focused && !second_page_button_ref->focused,
        "TabContainer focus traversal included an inactive page");
    event = {};
    event.type = PROTEUS_INPUT_MOUSE_BUTTON_DOWN;
    event.x = 150;
    event.y = 12;
    require(tabs_tree.dispatch_input(event, {200, 120}) && tabs_ref->current_tab == 1,
        "Clicking the second tab header did not select that page");
    require(tabs_ref->focused, "Clicking a tab header did not give it navigation focus");
    event = {};
    event.type = PROTEUS_INPUT_KEY_DOWN;
    event.action = PROTEUS_ACTION_LEFT;
    require(tabs_tree.dispatch_input(event, {200, 120}) && tabs_ref->current_tab == 0,
        "Left keyboard input did not switch to the previous tab");
    event.type = PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN;
    event.action = PROTEUS_ACTION_RIGHT;
    require(tabs_tree.dispatch_input(event, {200, 120}) && tabs_ref->current_tab == 1 &&
            changed_tabs == 3,
        "Right controller input did not switch tabs or emit tab_changed");
    require(tabs_tree.dispatch_input(event, {200, 120}) && tabs_ref->current_tab == 0 &&
            changed_tabs == 4,
        "Right tab navigation did not wrap to the first page");
    event.action = PROTEUS_ACTION_RIGHT;
    require(tabs_tree.dispatch_input(event, {200, 120}) && tabs_ref->current_tab == 1 &&
            changed_tabs == 5, "Tab focus did not continue after wrapping");
    require(!first_page_button_ref->focused && !second_page_button_ref->focused,
        "Tab switching left focus on a hidden page");
    require(tabs_tree.focus_next_control() && second_page_button_ref->focused,
        "Focus traversal did not enter the selected tab page");
    require(!tabs_ref->focused, "Moving focus to a child control did not clear tab focus");
    event = {};
    event.type = PROTEUS_INPUT_MOUSE_BUTTON_DOWN;
    event.x = 130;
    event.y = 50;
    require(tabs_tree.dispatch_input(event, {200, 120}) && page_two_presses == 1 &&
            page_one_presses == 0,
        "Pointer input was not restricted to the selected tab page");

    auto box_root = std::make_unique<proteus::Control>("BoxRoot");
    box_root->size = {240, 160};
    auto menu = std::make_unique<proteus::VBoxContainer>("Menu");
    menu->position = {20, 10};
    menu->size = {140, 100};
    menu->padding = 5;
    menu->separation = 4;
    auto menu_first = std::make_unique<proteus::Button>("First");
    menu_first->size = {100, 20};
    auto menu_second = std::make_unique<proteus::Button>("Second");
    menu_second->size = {100, 20};
    int menu_second_presses = 0;
    menu_second->pressed = [&]() { ++menu_second_presses; };
    menu->add_child(std::move(menu_first));
    menu->add_child(std::move(menu_second));
    box_root->add_child(std::move(menu));
    proteus::SceneTree box_tree(std::move(box_root));
    require(box_tree.pointer_down({30, 42}, {240, 160}) && menu_second_presses == 1,
        "Pointer routing did not use the VBoxContainer-computed child rectangle");

    auto scroll_root = std::make_unique<proteus::Control>("Root");
    scroll_root->size = {240, 160};
    auto scroll = std::make_unique<proteus::ScrollBox>("Viewport");
    scroll->position = {10, 10};
    scroll->size = {100, 50};
    auto offscreen_button = std::make_unique<proteus::Button>("BelowFold");
    offscreen_button->position = {0, 60};
    offscreen_button->size = {160, 20};
    int scroll_button_presses = 0;
    offscreen_button->pressed = [&]() { ++scroll_button_presses; };
    auto* scroll_ref = scroll.get();
    scroll->add_child(std::move(offscreen_button));
    scroll_root->add_child(std::move(scroll));
    proteus::SceneTree scroll_tree(std::move(scroll_root));
    require(scroll_ref->max_scroll_offset().x == 0 && scroll_ref->max_scroll_offset().y == 30,
        "ScrollBox did not respect its disabled horizontal axis or calculate vertical overflow");
    require(!scroll_tree.pointer_down({20, 70}, {240, 160}) && scroll_button_presses == 0,
        "ScrollBox allowed pointer input outside its clipped viewport");
    int scroll_signal_count = 0;
    scroll_ref->scrolled.connect([&](const proteus::Vector2&) { ++scroll_signal_count; });
    require(scroll_tree.scroll_at({20, 20}, 0, -1, {240, 160}) &&
            scroll_ref->scroll_offset.y == 30 && scroll_signal_count == 1,
        "ScrollBox wheel input did not clamp and emit its scrolled signal");
    event = {};
    event.type = PROTEUS_INPUT_KEY_DOWN;
    event.action = PROTEUS_ACTION_UP;
    require(scroll_tree.dispatch_input(event, {240, 160}) && scroll_ref->scroll_offset.y == 0,
        "Keyboard navigation did not scroll the focused ScrollBox");
    require(scroll_ref->set_scroll_offset({0, 30}),
        "ScrollBox could not restore its offset after the keyboard navigation check");
    require(scroll_tree.pointer_down({20, 40}, {240, 160}) && scroll_button_presses == 1,
        "Scrolled ScrollBox child did not receive pointer input at its visible position");
    event = {};
    event.type = PROTEUS_INPUT_MOUSE_BUTTON_DOWN;
    event.x = 106;
    event.y = 46;
    require(scroll_tree.dispatch_input(event, {240, 160}),
        "ScrollBox scrollbar thumb did not capture pointer input");
    event = {};
    event.type = PROTEUS_INPUT_MOUSE_MOVE;
    event.x = 106;
    event.y = 15;
    require(scroll_tree.dispatch_input(event, {240, 160}) && scroll_ref->scroll_offset.y == 0,
        "Dragging the ScrollBox scrollbar thumb did not update the scroll position");
    event.type = PROTEUS_INPUT_MOUSE_BUTTON_UP;
    require(scroll_tree.dispatch_input(event, {240, 160}) &&
            !scroll_tree.pointer_up() && scroll_signal_count >= 2,
        "Releasing the ScrollBox scrollbar did not end pointer capture and emit scrolling");
    scroll_ref->horizontal_scrolling = true;
    require(scroll_ref->max_scroll_offset().x == 60 &&
            scroll_ref->set_scroll_offset({60, 30}) && scroll_ref->scroll_offset.x == 60,
        "ScrollBox horizontal scrolling toggle did not enable horizontal overflow");

    return 0;
  } catch (const std::exception& error) {
    std::fprintf(stderr, "%s\n", error.what());
    return 1;
  }
}
