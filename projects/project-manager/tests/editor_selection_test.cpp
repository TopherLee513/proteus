#include "project_editor_screen.hpp"

#include <proteus/sdl2.h>

#include <SDL.h>

#include <chrono>
#include <cstdlib>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <string>

namespace {
void click(ProjectEditorScreen& screen, int x, int y) {
    SDL_Event event{};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.x = x;
    event.button.y = y;
    screen.handle_event(&event);
    event.type = SDL_MOUSEBUTTONUP;
    screen.handle_event(&event);
}

void drag(ProjectEditorScreen& screen, int from_x, int from_y, int to_x, int to_y) {
    SDL_Event event{};
    event.type = SDL_MOUSEBUTTONDOWN;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.x = from_x;
    event.button.y = from_y;
    screen.handle_event(&event);
    event = SDL_Event{};
    event.type = SDL_MOUSEMOTION;
    event.motion.state = SDL_BUTTON_LMASK;
    event.motion.x = to_x;
    event.motion.y = to_y;
    screen.handle_event(&event);
    event = SDL_Event{};
    event.type = SDL_MOUSEBUTTONUP;
    event.button.button = SDL_BUTTON_LEFT;
    event.button.x = to_x;
    event.button.y = to_y;
    screen.handle_event(&event);
}

void click_inspector_field(ProjectEditorScreen& screen, std::size_t row) {
    click(screen, 1000, 190 + static_cast<int>(row) * 33);
}

void click_inspector_apply(ProjectEditorScreen& screen) { click(screen, 920, 632); }
void click_inspector_undo(ProjectEditorScreen& screen) { click(screen, 1106, 632); }
void click_inspector_redo(ProjectEditorScreen& screen) { click(screen, 1192, 632); }

void scroll_inspector(ProjectEditorScreen& screen, SDL_Window* window, int notches) {
    SDL_WarpMouseInWindow(window, 1000, 400);
    SDL_PumpEvents();
    SDL_Event event{};
    event.type = SDL_MOUSEWHEEL;
    event.wheel.y = -notches;
    screen.handle_event(&event);
}

void click_inspector_scrolled_field(ProjectEditorScreen& screen, std::size_t row,
                                    int scroll_pixels) {
    click(screen, 1000, 190 + static_cast<int>(row) * 33 - scroll_pixels);
}

void select_all(ProjectEditorScreen& screen) {
    SDL_Event event{};
    event.type = SDL_KEYDOWN;
    event.key.keysym.sym = SDLK_a;
    event.key.keysym.mod = KMOD_CTRL;
    screen.handle_event(&event);
}

void press_key(ProjectEditorScreen& screen, SDL_Keycode key) {
    SDL_Event event{};
    event.type = SDL_KEYDOWN;
    event.key.keysym.sym = key;
    screen.handle_event(&event);
}

void enter_text(ProjectEditorScreen& screen, const char* value) {
    SDL_Event event{};
    event.type = SDL_TEXTINPUT;
    SDL_strlcpy(event.text.text, value, sizeof(event.text.text));
    screen.handle_event(&event);
}

bool save_renderer_capture(SDL_Renderer* renderer, const char* path) {
    int width = 0;
    int height = 0;
    if (SDL_GetRendererOutputSize(renderer, &width, &height) != 0 || width <= 0 || height <= 0)
        return false;
    auto* surface = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_RGBA32);
    if (!surface) return false;
    const bool read = SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_RGBA32,
        surface->pixels, surface->pitch) == 0;
    const bool saved = read && SDL_SaveBMP(surface, path) == 0;
    SDL_FreeSurface(surface);
    return saved;
}

bool right_edge_contains_line_edit_text(SDL_Renderer* renderer) {
    int width = 0;
    int height = 0;
    if (SDL_GetRendererOutputSize(renderer, &width, &height) != 0 || width < 1225 || height < 534)
        return false;
    auto* surface = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_RGBA32);
    if (!surface) return false;
    if (SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_RGBA32,
            surface->pixels, surface->pitch) != 0) {
        SDL_FreeSurface(surface);
        return false;
    }
    bool found = false;
    for (int y = 509; y < 533 && !found; ++y) {
        for (int x = 1175; x < 1222; ++x) {
            const auto* row = static_cast<const Uint8*>(surface->pixels) + y * surface->pitch;
            const auto pixel = reinterpret_cast<const Uint32*>(row)[x];
            Uint8 red = 0, green = 0, blue = 0, alpha = 0;
            SDL_GetRGBA(pixel, surface->format, &red, &green, &blue, &alpha);
            if (red > 150 && green > 150 && blue > 150 && alpha > 180) {
                found = true;
                break;
            }
        }
    }
    SDL_FreeSurface(surface);
    return found;
}

bool geometry_matches(const std::filesystem::path& project, const char* position_value,
                      const char* size_value, const char* text_value,
                      const char* placeholder_value, const char* editable_value) {
    const auto saved = proteus::host::load_scene_document(project, "scenes/main.scene.json");
    const auto& player_name = saved.root.children.at(6);
    const auto get = [&player_name](const char* key, const char* fallback) {
        const auto found = player_name.properties.find(key);
        return found == player_name.properties.end() ? std::string(fallback) : found->second;
    };
    const auto actual_position = get("position", "");
    const auto actual_size = get("size", "");
    const auto actual_text = get("text", "");
    const auto actual_placeholder = get("placeholder", "");
    const auto actual_editable = get("editable", "true");
    if (actual_position != position_value || actual_size != size_value ||
        actual_text != text_value || actual_placeholder != placeholder_value ||
        actual_editable != editable_value) {
        std::fprintf(stderr, "scene values: position='%s' size='%s' text='%s' placeholder='%s' editable='%s'\n",
            actual_position.c_str(), actual_size.c_str(), actual_text.c_str(),
            actual_placeholder.c_str(), actual_editable.c_str());
        return false;
    }
    return true;
}

const proteus::host::SceneNode* find_scene_node(const proteus::host::SceneNode& node,
                                                const std::string& name) {
    if (node.name == name) return &node;
    for (const auto& child : node.children)
        if (const auto* found = find_scene_node(child, name)) return found;
    return nullptr;
}

bool property_matches(const std::filesystem::path& project, const char* node_name,
                      const char* key, const char* expected) {
    const auto saved = proteus::host::load_scene_document(project, "scenes/main.scene.json");
    const auto* node = find_scene_node(saved.root, node_name);
    if (!node) return false;
    const auto found = node->properties.find(key);
    if (found == node->properties.end() || found->second != expected) {
        std::fprintf(stderr, "%s.%s is '%s', expected '%s'\n", node_name, key,
            found == node->properties.end() ? "<missing>" : found->second.c_str(), expected);
        return false;
    }
    return true;
}

bool property_is_missing(const std::filesystem::path& project, const char* node_name,
                         const char* key) {
    const auto saved = proteus::host::load_scene_document(project, "scenes/main.scene.json");
    const auto* node = find_scene_node(saved.root, node_name);
    return node && node->properties.find(key) == node->properties.end();
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    if (proteus_sdl2_init() != 0) {
        std::fprintf(stderr, "SDL init failed: %s\n", proteus_sdl2_error());
        return 3;
    }
    SDL_Window* window = SDL_CreateWindow("Proteus Editor selection test",
        SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 1280, 820, 0);
    if (!window) {
        std::fprintf(stderr, "window creation failed: %s\n", SDL_GetError());
        proteus_sdl2_shutdown();
        return 4;
    }
    auto* renderer = static_cast<SDL_Renderer*>(proteus_sdl2_create_renderer(window));
    if (!renderer) {
        std::fprintf(stderr, "renderer creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        proteus_sdl2_shutdown();
        return 5;
    }

    int result = 0;
    const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto test_project = std::filesystem::temp_directory_path() /
        ("proteus-editor-selection-" + std::to_string(unique));
    try {
        std::filesystem::copy(argv[1], test_project,
            std::filesystem::copy_options::recursive);
        {
            ProjectEditorScreen screen(renderer, test_project);
            // Scene Tree starts below its Add/Remove actions. PlayerName is
            // row seven in the expanded sample scene's depth-first order.
            click(screen, 32, 530 + 7 * 28 + 14);
            if (screen.selected_node_name() != "PlayerName") {
                std::fprintf(stderr, "scene tree selected '%s', expected PlayerName\n",
                    screen.selected_node_name().c_str());
                result = 6;
            }
            if (result == 0) {
                drag(screen, 326, 414, 346, 429);
                if (!property_matches(test_project, "PlayerName", "position", "92, 275")) {
                    std::fprintf(stderr, "Viewport drag did not save NodeUI position\n");
                    result = 59;
                }
                click_inspector_undo(screen);
                if (result == 0 && !property_matches(test_project,
                        "PlayerName", "position", "72,260")) {
                    std::fprintf(stderr, "Undo did not restore viewport drag\n");
                    result = 60;
                }
                drag(screen, 805, 438, 830, 448);
                if (result == 0 && !property_matches(test_project, "PlayerName", "size", "521, 54")) {
                    std::fprintf(stderr, "Viewport resize handle did not save NodeUI size\n");
                    result = 61;
                }
                click_inspector_undo(screen);
                if (result == 0 && !property_matches(test_project,
                        "PlayerName", "size", "496,44")) {
                    std::fprintf(stderr, "Undo did not restore viewport resize\n");
                    result = 62;
                }
            }
            std::string error;
            if (result == 0) {
                // Enter geometry through the real LineEdit and Apply button
                // path, then validate the atomic scene document on disk.
                click_inspector_field(screen, 0);
                select_all(screen);
                enter_text(screen, "271.25, 205.75");
                click_inspector_field(screen, 1);
                select_all(screen);
                enter_text(screen, "280.25, 44.5");
                click_inspector_field(screen, 10);
                select_all(screen);
                enter_text(screen, "Pilot");
                click_inspector_field(screen, 11);
                select_all(screen);
                enter_text(screen, "Enter name");
                scroll_inspector(screen, window, 1);
                click_inspector_scrolled_field(screen, 13, 33);
                click_inspector_apply(screen);
                click_inspector_field(screen, 0);
                select_all(screen);
                enter_text(screen, "1, 2, extra");
                click_inspector_apply(screen);
                click_inspector_undo(screen);
                if (!geometry_matches(test_project, "72,260", "496,44", "", "Player name", "true")) {
                    std::fprintf(stderr, "Undo did not restore the initial scene geometry\n");
                    result = 7;
                }
                click_inspector_redo(screen);
                if (result == 0 && !geometry_matches(test_project,
                        "271.25, 205.75", "280.25, 44.5", "Pilot", "Enter name", "false")) {
                    std::fprintf(stderr, "Redo did not restore the edited scene geometry\n");
                    result = 8;
                }
                click_inspector_field(screen, 2);
                select_all(screen);
                enter_text(screen, "0, 0, 1, 1");
                click_inspector_apply(screen);
                if (result == 0 && !property_matches(test_project, "PlayerName", "anchors", "0, 0, 1, 1")) {
                    std::fprintf(stderr, "Control anchors were not saved\n");
                    result = 25;
                }
                click_inspector_undo(screen);
                if (result == 0 && !property_is_missing(test_project, "PlayerName", "anchors")) {
                    std::fprintf(stderr, "Control anchor Undo did not restore defaults\n");
                    result = 26;
                }
                click_inspector_redo(screen);
                if (result == 0 && !property_matches(test_project, "PlayerName", "anchors", "0, 0, 1, 1")) {
                    std::fprintf(stderr, "Control anchor Redo failed\n");
                    result = 27;
                }
                click_inspector_field(screen, 2);
                select_all(screen);
                enter_text(screen, "0, 0, 2, 1");
                click_inspector_apply(screen);
                if (result == 0 && !property_matches(test_project,
                        "PlayerName", "anchors", "0, 0, 1, 1")) {
                    std::fprintf(stderr, "Invalid normalized anchors changed the scene\n");
                    result = 39;
                }
                if (result == 0 && !screen.has_inspector_validation_error()) {
                    std::fprintf(stderr, "Invalid anchors did not show Inspector validation feedback\n");
                    result = 42;
                }
                if (result == 0 && !screen.render(error)) {
                    std::fprintf(stderr, "Inspector validation state did not render: %s\n", error.c_str());
                    result = 43;
                }
                click_inspector_field(screen, 2);
                select_all(screen);
                enter_text(screen, "0, 0, 1, 1");
                click_inspector_apply(screen);
                if (result == 0 && screen.has_inspector_validation_error()) {
                    std::fprintf(stderr, "Corrected anchors left a stale Inspector error\n");
                    result = 44;
                }
                click_inspector_field(screen, 12);
                select_all(screen);
                enter_text(screen, "48");
                click_inspector_apply(screen);
                if (result == 0 && !property_matches(test_project, "PlayerName", "max_length", "48")) {
                    std::fprintf(stderr, "LineEdit maximum length was not saved\n");
                    result = 28;
                }
                click_inspector_undo(screen);
                if (result == 0 && !property_matches(test_project, "PlayerName", "max_length", "32")) {
                    std::fprintf(stderr, "LineEdit maximum length Undo failed\n");
                    result = 29;
                }
                click_inspector_redo(screen);
                if (result == 0 && !property_matches(test_project, "PlayerName", "max_length", "48")) {
                    std::fprintf(stderr, "LineEdit maximum length Redo failed\n");
                    result = 30;
                }
                click_inspector_field(screen, 3);
                select_all(screen);
                enter_text(screen, "10, 20, -10, -20");
                click_inspector_apply(screen);
                if (result == 0 && !property_matches(test_project,
                        "PlayerName", "offsets", "10, 20, -10, -20")) {
                    std::fprintf(stderr, "Control offsets were not saved\n");
                    result = 36;
                }
                click_inspector_field(screen, 4);
                select_all(screen);
                enter_text(screen, "20, 12");
                click_inspector_apply(screen);
                if (result == 0 && !property_matches(test_project,
                        "PlayerName", "custom_minimum_size", "20, 12")) {
                    std::fprintf(stderr, "Control minimum size was not saved\n");
                    result = 37;
                }
                const struct { std::size_t row; const char* key; const char* expected; } state_fields[] = {
                    {5, "enabled", "false"}, {6, "expand_horizontal", "true"},
                    {7, "expand_vertical", "true"}, {8, "visible", "false"}
                };
                for (const auto& field : state_fields) {
                    click_inspector_field(screen, field.row);
                    click_inspector_apply(screen);
                    if (result == 0 && !property_matches(test_project,
                            "PlayerName", field.key, field.expected)) {
                        std::fprintf(stderr, "Control property '%s' was not saved\n", field.key);
                        result = 38;
                        break;
                    }
                }
                click(screen, 32, 530 + 2 * 28 + 14);
                if (screen.selected_node_name() != "ProteusLogo") {
                    std::fprintf(stderr, "texture node selection failed\n");
                    result = 9;
                }
                if (result == 0) {
                    click_inspector_field(screen, 10);
                    select_all(screen);
                    enter_text(screen, "assets/icon.png");
                    click_inspector_apply(screen);
                    if (!property_matches(test_project, "ProteusLogo", "texture", "assets/icon.png")) {
                        std::fprintf(stderr, "TextureRect resource path was not saved\n");
                        result = 10;
                    }
                    click_inspector_field(screen, 10);
                    select_all(screen);
                    enter_text(screen, "../../outside.png");
                    click_inspector_apply(screen);
                    if (result == 0 && !property_matches(test_project,
                            "ProteusLogo", "texture", "assets/icon.png")) {
                        std::fprintf(stderr, "invalid resource traversal changed the scene\n");
                        result = 11;
                    }
                    if (result == 0 && !screen.has_inspector_validation_error()) {
                        std::fprintf(stderr, "Invalid resource path did not show Inspector feedback\n");
                        result = 45;
                    }
                    click_inspector_undo(screen);
                    if (result == 0 && !property_matches(test_project,
                            "ProteusLogo", "texture", "assets/images/mascot.png")) {
                        std::fprintf(stderr, "TextureRect Undo did not restore its asset\n");
                        result = 12;
                    }
                    click_inspector_redo(screen);
                    if (result == 0 && !property_matches(test_project,
                            "ProteusLogo", "texture", "assets/icon.png")) {
                        std::fprintf(stderr, "TextureRect Redo did not restore its asset\n");
                        result = 13;
                    }
                }
                click(screen, 32, 530 + 3 * 28 + 14);
                if (screen.selected_node_name() != "Title") {
                    std::fprintf(stderr, "Label node selection failed\n");
                    result = 14;
                }
                if (result == 0) {
                    click_inspector_field(screen, 10);
                    select_all(screen);
                    enter_text(screen, "Proteus Engine Test");
                    click_inspector_apply(screen);
                    if (!property_matches(test_project,
                            "Title", "text", "Proteus Engine Test")) {
                        std::fprintf(stderr, "Label text property was not saved\n");
                        result = 15;
                    }
                    click_inspector_undo(screen);
                    if (result == 0 && !property_matches(test_project,
                            "Title", "text", "PROTEUS ENGINE")) {
                        std::fprintf(stderr, "Label text Undo did not restore its value\n");
                        result = 16;
                    }
                    click_inspector_redo(screen);
                    if (result == 0 && !property_matches(test_project,
                            "Title", "text", "Proteus Engine Test")) {
                        std::fprintf(stderr, "Label text Redo failed\n");
                        result = 17;
                    }
                    click_inspector_field(screen, 11);
                    click_inspector_apply(screen);
                    if (result == 0 && !property_matches(test_project,
                            "Title", "autowrap", "true")) {
                        std::fprintf(stderr, "Label autowrap property was not saved\n");
                        result = 18;
                    }
                    click_inspector_undo(screen);
                    if (result == 0 && !property_is_missing(test_project, "Title", "autowrap")) {
                        std::fprintf(stderr, "Label autowrap Undo did not restore the default\n");
                        result = 19;
                    }
                    click_inspector_redo(screen);
                    if (result == 0 && !property_matches(test_project,
                            "Title", "autowrap", "true")) {
                        std::fprintf(stderr, "Label autowrap Redo failed\n");
                        result = 20;
                    }
                }
                click(screen, 32, 530 + 9 * 28 + 14);
                if (screen.selected_node_name() != "StartButton") {
                    std::fprintf(stderr, "button node selection failed\n");
                    result = 21;
                }
                if (result == 0) {
                    click_inspector_field(screen, 10);
                    select_all(screen);
                    enter_text(screen, "Launch Game");
                    click_inspector_apply(screen);
                    if (!property_matches(test_project, "StartButton", "text", "Launch Game")) {
                        std::fprintf(stderr, "Button text was not saved\n");
                        result = 22;
                    }
                    click_inspector_undo(screen);
                    if (result == 0 && !property_matches(test_project, "StartButton", "text", "Start Sample")) {
                        std::fprintf(stderr, "Button text Undo failed\n");
                        result = 23;
                    }
                    click_inspector_redo(screen);
                    if (result == 0 && !property_matches(test_project,
                            "StartButton", "text", "Launch Game")) {
                        std::fprintf(stderr, "Button text Redo failed\n");
                        result = 24;
                    }
                }
                click(screen, 32, 530 + 8 * 28 + 14);
                if (screen.selected_node_name() != "MusicEnabled") {
                    std::fprintf(stderr, "CheckBox node selection failed\n");
                    result = 31;
                }
                if (result == 0) {
                    click_inspector_field(screen, 10);
                    click_inspector_apply(screen);
                    if (!property_matches(test_project, "MusicEnabled", "checked", "false")) {
                        std::fprintf(stderr, "CheckBox checked state was not saved\n");
                        result = 32;
                    }
                    click_inspector_undo(screen);
                    if (result == 0 && !property_matches(test_project, "MusicEnabled", "checked", "true")) {
                        std::fprintf(stderr, "CheckBox checked state Undo failed\n");
                        result = 33;
                    }
                    click_inspector_redo(screen);
                    if (result == 0 && !property_matches(test_project, "MusicEnabled", "checked", "false")) {
                        std::fprintf(stderr, "CheckBox checked state Redo failed\n");
                        result = 34;
                    }
                    click_inspector_field(screen, 11);
                    select_all(screen);
                    enter_text(screen, "Enable soundtrack");
                    click_inspector_apply(screen);
                    if (result == 0 && !property_matches(test_project,
                            "MusicEnabled", "text", "Enable soundtrack")) {
                        std::fprintf(stderr, "CheckBox caption was not saved\n");
                        result = 35;
                    }
                }
                click(screen, 32, 530 + 0 * 28 + 14);
                if (screen.selected_node_name() != "MainMenu") {
                    std::fprintf(stderr, "root Control selection failed\n");
                    result = 46;
                }
                if (result == 0) {
                    click_inspector_field(screen, 9);
                    click_inspector_apply(screen);
                    if (!property_matches(test_project, "MainMenu", "theme_override", "true")) {
                        std::fprintf(stderr, "Theme override was not enabled\n");
                        result = 47;
                    }
                    scroll_inspector(screen, window, 4);
                    click_inspector_scrolled_field(screen, 14, 168);
                    select_all(screen);
                    enter_text(screen, "1, 0, 0, 1");
                    click_inspector_apply(screen);
                    if (result == 0 && !property_matches(test_project,
                            "MainMenu", "theme_text", "1, 0, 0, 1")) {
                        std::fprintf(stderr, "Theme text color was not saved\n");
                        result = 48;
                    }
                    click_inspector_undo(screen);
                    if (result == 0 && !property_is_missing(test_project, "MainMenu", "theme_text")) {
                        std::fprintf(stderr, "Theme color Undo did not restore its default\n");
                        result = 49;
                    }
                    click_inspector_redo(screen);
                    if (result == 0 && !property_matches(test_project,
                            "MainMenu", "theme_text", "1, 0, 0, 1")) {
                        std::fprintf(stderr, "Theme color Redo failed\n");
                        result = 50;
                    }
                    scroll_inspector(screen, window, 4);
                    click_inspector_scrolled_field(screen, 14, 168);
                    select_all(screen);
                    enter_text(screen, "2, 0, 0, 1");
                    click_inspector_apply(screen);
                    if (result == 0 && (!screen.has_inspector_validation_error() ||
                        !property_matches(test_project, "MainMenu", "theme_text", "1, 0, 0, 1"))) {
                        std::fprintf(stderr, "Invalid theme color was not rejected with field feedback\n");
                        result = 54;
                    }
                    scroll_inspector(screen, window, 5);
                    click_inspector_scrolled_field(screen, 14, 241);
                    select_all(screen);
                    enter_text(screen, "1, 0, 0, 1");
                    click_inspector_apply(screen);
                    if (result == 0 && screen.has_inspector_validation_error()) {
                        std::fprintf(stderr, "Corrected theme color left stale validation feedback\n");
                        result = 55;
                    }
                    scroll_inspector(screen, window, 5);
                    click_inspector_scrolled_field(screen, 17, 203);
                    select_all(screen);
                    enter_text(screen, "16");
                    click_inspector_apply(screen);
                    if (result == 0 && !property_matches(test_project,
                            "MainMenu", "theme_padding", "16")) {
                        std::fprintf(stderr, "Theme padding was not saved\n");
                        result = 51;
                    }
                    click_inspector_undo(screen);
                    if (result == 0 && !property_is_missing(test_project,
                            "MainMenu", "theme_padding")) {
                        std::fprintf(stderr, "Theme padding Undo did not restore its default\n");
                        result = 52;
                    }
                    click_inspector_redo(screen);
                    if (result == 0 && !property_matches(test_project,
                            "MainMenu", "theme_padding", "16")) {
                        std::fprintf(stderr, "Theme padding Redo failed\n");
                        result = 53;
                    }
                }
            }
            if (result == 0 && !screen.render(error)) {
                std::fprintf(stderr, "Engine Editor render failed: %s\n", error.c_str());
                result = 22;
            }
            if (result == 0) {
                screen.resize(1280, 720);
                if (!screen.render(error)) {
                    std::fprintf(stderr, "Editor render after resize failed: %s\n", error.c_str());
                    result = 40;
                }
                screen.resize(1280, 820);
                if (result == 0 && !screen.render(error)) {
                    std::fprintf(stderr, "Editor render after restoring size failed: %s\n", error.c_str());
                    result = 41;
                }
            }
            if (result == 0) {
                scroll_inspector(screen, window, -100);
                click_inspector_field(screen, 10);
                press_key(screen, SDLK_END);
                if (!screen.render(error)) {
                    std::fprintf(stderr, "Editor render with horizontally scrolled field failed: %s\n",
                        error.c_str());
                    result = 57;
                } else if (!right_edge_contains_line_edit_text(renderer)) {
                    std::fprintf(stderr, "End-of-line text did not remain visible at the right side of the field\n");
                    result = 58;
                }
            }
            if (result == 0) {
                click(screen, 32, 530 + 14);
                click(screen, 50, 373); // Add Label in the Scene Tree toolbar.
                if (!find_scene_node(proteus::host::load_scene_document(
                        test_project, "scenes/main.scene.json").root, "Label")) {
                    std::fprintf(stderr, "Scene Tree did not add a Label node\n");
                    result = 63;
                }
                click(screen, 50, 509); // Remove selected.
                auto after_remove = proteus::host::load_scene_document(
                    test_project, "scenes/main.scene.json");
                if (result == 0 && find_scene_node(after_remove.root, "Label")) {
                    std::fprintf(stderr, "Scene Tree did not remove its selected node\n");
                    result = 64;
                }
                click_inspector_undo(screen);
                auto after_undo = proteus::host::load_scene_document(
                    test_project, "scenes/main.scene.json");
                if (result == 0 && !find_scene_node(after_undo.root, "Label")) {
                    std::fprintf(stderr, "Undo did not restore the removed NodeUI\n");
                    result = 65;
                }
                click_inspector_redo(screen);
                auto after_redo = proteus::host::load_scene_document(
                    test_project, "scenes/main.scene.json");
                if (result == 0 && find_scene_node(after_redo.root, "Label")) {
                    std::fprintf(stderr, "Redo did not remove the NodeUI again\n");
                    result = 66;
                }
            }
            if (result == 0) {
                if (const char* capture_path = std::getenv("PROTEUS_EDITOR_TEST_SCREENSHOT")) {
                    if (!save_renderer_capture(renderer, capture_path)) {
                        std::fprintf(stderr, "Could not save Editor screenshot: %s\n", SDL_GetError());
                        result = 56;
                    }
                }
            }
        }
        if (result == 0 && !geometry_matches(test_project,
                "271.25, 205.75", "280.25, 44.5", "Pilot", "Enter name", "false")) {
            std::fprintf(stderr, "saved scene did not preserve edited geometry\n");
            result = 23;
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Editor selection test failed: %s\n", error.what());
        result = 24;
    }
    std::error_code remove_error;
    std::filesystem::remove_all(test_project, remove_error);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    proteus_sdl2_shutdown();
    return result;
}
