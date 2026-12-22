#include "project_editor_screen.hpp"

#include <proteus/sdl2.h>

#include <SDL.h>

#include <chrono>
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

void select_all(ProjectEditorScreen& screen) {
    SDL_Event event{};
    event.type = SDL_KEYDOWN;
    event.key.keysym.sym = SDLK_a;
    event.key.keysym.mod = KMOD_CTRL;
    screen.handle_event(&event);
}

void enter_text(ProjectEditorScreen& screen, const char* value) {
    SDL_Event event{};
    event.type = SDL_TEXTINPUT;
    SDL_strlcpy(event.text.text, value, sizeof(event.text.text));
    screen.handle_event(&event);
}

bool geometry_matches(const std::filesystem::path& project, const char* position_value,
                      const char* size_value) {
    const auto saved = proteus::host::load_scene_document(project, "scenes/main.scene.json");
    const auto& player_name = saved.root.children.at(5);
    const auto position = player_name.properties.find("position");
    const auto size = player_name.properties.find("size");
    return position != player_name.properties.end() && position->second == position_value &&
           size != player_name.properties.end() && size->second == size_value;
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
            // Scene Tree starts at (24, 336) in the 1280x820 Editor. PlayerName
            // is row six in the sample scene's depth-first order.
            click(screen, 32, 336 + 6 * 28 + 14);
            if (screen.selected_node_name() != "PlayerName") {
                std::fprintf(stderr, "scene tree selected '%s', expected PlayerName\n",
                    screen.selected_node_name().c_str());
                result = 6;
            }
            std::string error;
            if (result == 0) {
                // Enter geometry through the real LineEdit and Apply button
                // path, then validate the atomic scene document on disk.
                click(screen, 1000, 192);
                select_all(screen);
                enter_text(screen, "271.25, 205.75");
                click(screen, 1000, 232);
                select_all(screen);
                enter_text(screen, "280.25, 44.5");
                click(screen, 920, 280);
                click(screen, 1000, 192);
                select_all(screen);
                enter_text(screen, "1, 2, extra");
                click(screen, 920, 280);
                click(screen, 1106, 280);
                if (!geometry_matches(test_project, "260,195", "280,44")) {
                    std::fprintf(stderr, "Undo did not restore the initial scene geometry\n");
                    result = 7;
                }
                click(screen, 1192, 280);
                if (result == 0 && !geometry_matches(test_project,
                        "271.25, 205.75", "280.25, 44.5")) {
                    std::fprintf(stderr, "Redo did not restore the edited scene geometry\n");
                    result = 8;
                }
            }
            if (result == 0 && !screen.render(error)) {
                std::fprintf(stderr, "Engine Editor render failed: %s\n", error.c_str());
                result = 9;
            }
        }
        if (result == 0 && !geometry_matches(test_project, "271.25, 205.75", "280.25, 44.5")) {
            std::fprintf(stderr, "saved scene did not preserve edited geometry\n");
            result = 10;
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Editor selection test failed: %s\n", error.what());
        result = 11;
    }
    std::error_code remove_error;
    std::filesystem::remove_all(test_project, remove_error);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    proteus_sdl2_shutdown();
    return result;
}
