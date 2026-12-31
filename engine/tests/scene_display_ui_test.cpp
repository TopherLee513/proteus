#include <proteus/ui_sdl2.hpp>

#include <SDL.h>

#include <cstdio>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

SDL_Color pixel_at(SDL_Renderer* renderer, int x, int y) {
    std::vector<uint8_t> pixels(64u * 64u * 4u);
    if (SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_RGBA32,
                             pixels.data(), 64 * 4) != 0)
        throw std::runtime_error(SDL_GetError());
    const size_t offset = static_cast<size_t>(y * 64 + x) * 4u;
    return SDL_Color{pixels[offset], pixels[offset + 1], pixels[offset + 2], pixels[offset + 3]};
}
}

int main() {
    SDL_Surface* surface = nullptr;
    SDL_Renderer* native = nullptr;
    try {
        proteus::NodeUI anchored("ResponsiveControl");
        anchored.anchors = {1, 1, 1, 1};
        anchored.offsets = {-34, -28, -8, -8};
        const auto compact_rect = proteus::resolve_control_rect(anchored, {}, {800, 600});
        const auto wide_rect = proteus::resolve_control_rect(anchored, {}, {1280, 800});
        require(compact_rect.position.x == 766 && compact_rect.position.y == 572 &&
                compact_rect.size.x == 26 && compact_rect.size.y == 20,
                "Bottom-right anchor did not resolve at the compact viewport size");
        require(wide_rect.position.x == 1246 && wide_rect.position.y == 772 &&
                wide_rect.size.x == compact_rect.size.x && wide_rect.size.y == compact_rect.size.y,
                "Bottom-right anchor did not preserve offsets when the viewport resized");
        if (SDL_Init(SDL_INIT_VIDEO) != 0) throw std::runtime_error(SDL_GetError());
        surface = SDL_CreateRGBSurfaceWithFormat(0, 64, 64, 32, SDL_PIXELFORMAT_RGBA32);
        if (!surface) throw std::runtime_error(SDL_GetError());
        native = SDL_CreateSoftwareRenderer(surface);
        if (!native) throw std::runtime_error(SDL_GetError());

        auto root = std::make_unique<proteus::Control>("Root");
        auto primary = std::make_unique<proteus::Button>("Primary");
        primary->position = {4, 4};
        primary->size = {24, 24};
        primary->normal_color = {1, 0, 0, 1};
        auto logo = std::make_unique<proteus::TextureRect>("Logo");
        logo->position = {4, 36};
        logo->size = {24, 24};
        logo->texture_path = std::string(PROTEUS_TEST_ASSET_DIR) + "/icon.png";
        auto gamepad = std::make_unique<proteus::WiiUGamePadViewport>("GamePad");
        auto panel = std::make_unique<proteus::Panel>("ThemedPanel");
        panel->position = {32, 4};
        panel->size = {24, 24};
        auto color_rect = std::make_unique<proteus::ColorRect>("AccentRect");
        color_rect->position = {4, 60};
        color_rect->size = {24, 4};
        color_rect->color = {0, 0.4f, 1, 1};
        auto theme = std::make_shared<proteus::Theme>();
        theme->panel_background = {0, 1, 0, 1};
        theme->panel_border = {1, 1, 0, 1};
        theme->border_width = 2;
        panel->theme = theme;
        auto secondary = std::make_unique<proteus::Button>("Secondary");
        secondary->position = {36, 36};
        secondary->size = {24, 24};
        secondary->normal_color = {0, 0, 1, 1};
        auto list = std::make_unique<proteus::ItemList>("Items");
        list->position = {32, 36};
        list->size = {24, 24};
        list->items = {"One", "Two"};
        list->row_height = 12;
        list->selected = 0;
        gamepad->add_child(std::move(secondary));
        root->add_child(std::move(primary));
        root->add_child(std::move(logo));
        root->add_child(std::move(panel));
        root->add_child(std::move(color_rect));
        root->add_child(std::move(list));
        root->add_child(std::move(gamepad));

        proteus::Sdl2UiRenderer ui(native);
        std::string error;
        const bool font_ready = ui.set_font(std::string(PROTEUS_TEST_ASSET_DIR) + "/fonts/DejaVuSans.ttf", 10, error);
        require(font_ready, error.c_str());
        SDL_SetRenderDrawColor(native, 0, 0, 0, 255);
        SDL_RenderClear(native);
        const bool root_drawn = ui.draw(*root, error);
        require(root_drawn, error.c_str());
        auto main_pixel = pixel_at(native, 12, 12);
        auto hidden_gamepad_pixel = pixel_at(native, 60, 60);
        require(main_pixel.r > 240 && main_pixel.b < 16,
                "Primary display did not draw its own button");
        require(hidden_gamepad_pixel.r < 16 && hidden_gamepad_pixel.b < 16,
                "Primary display drew a GamePad-only button");
        auto logo_pixel = pixel_at(native, 16, 48);
        require(logo_pixel.r != 0 || logo_pixel.g != 0 || logo_pixel.b != 0,
                "TextureRect did not render its loaded image");
        const auto themed_panel_pixel = pixel_at(native, 42, 14);
        const auto themed_panel_border_pixel = pixel_at(native, 32, 8);
        require(themed_panel_pixel.g > 240 && themed_panel_pixel.r < 16,
                "Panel did not render its inherited theme background");
        require(themed_panel_border_pixel.r > 240 && themed_panel_border_pixel.g > 240,
                "Panel did not render its theme border");
        const auto color_rect_pixel = pixel_at(native, 12, 62);
        require(color_rect_pixel.b > 240 && color_rect_pixel.r < 16,
                "ColorRect did not render its authored color");
        const auto item_selected_pixel = pixel_at(native, 36, 40);
        require(item_selected_pixel.r > 80 && item_selected_pixel.r > item_selected_pixel.g * 2,
                "ItemList did not render its selected row with the accent color");

        auto tabs_root = std::make_unique<proteus::Control>("TabRenderRoot");
        auto tabs = std::make_unique<proteus::TabContainer>("RenderTabs");
        tabs->position = {2, 2};
        tabs->size = {60, 30};
        tabs->tab_bar_height = 16;
        tabs->add_child(std::make_unique<proteus::Control>("Overview"));
        tabs->add_child(std::make_unique<proteus::Control>("Selected"));
        auto* tabs_ref = tabs.get();
        tabs_root->add_child(std::move(tabs));
        proteus::SceneTree tabs_tree(std::move(tabs_root));
        require(tabs_tree.pointer_down({46, 8}, {64, 64}) && tabs_ref->focused &&
                tabs_ref->current_tab == 1,
                "Tab header click did not select and focus its page");
        SDL_SetRenderDrawColor(native, 0, 0, 0, 255);
        SDL_RenderClear(native);
        const bool tabs_drawn = ui.draw(*tabs_tree.root(), error);
        require(tabs_drawn, error.c_str());
        const auto focused_tab_border = pixel_at(native, 33, 3);
        require(focused_tab_border.r > 220 && focused_tab_border.g > 220 && focused_tab_border.b > 210,
                "Focused tab header did not render a visible focus outline");
        std::size_t title_pixels = 0;
        const auto tab_pixels = [&]() {
            std::size_t count = 0;
            for (int y = 4; y < 16; ++y) {
                for (int x = 33; x < 59; ++x) {
                    const auto pixel = pixel_at(native, x, y);
                    if (pixel.r > 190 && pixel.g > 190 && pixel.b > 170) ++count;
                }
            }
            return count;
        };
        title_pixels = tab_pixels();
        require(title_pixels > 4, "Tab page name was not rendered in the selected header");

        auto box_root = std::make_unique<proteus::Control>("BoxRenderRoot");
        box_root->size = {64, 64};
        auto menu = std::make_unique<proteus::VBoxContainer>("Menu");
        menu->position = {2, 18};
        menu->size = {60, 44};
        menu->padding = 2;
        menu->separation = 2;
        auto first_row = std::make_unique<proteus::Button>("GreenRow");
        first_row->size = {30, 10};
        first_row->normal_color = {0, 1, 0, 1};
        auto second_row = std::make_unique<proteus::Button>("RedRow");
        second_row->size = {30, 10};
        second_row->normal_color = {1, 0, 0, 1};
        menu->add_child(std::move(first_row));
        menu->add_child(std::move(second_row));
        box_root->add_child(std::move(menu));
        SDL_SetRenderDrawColor(native, 0, 0, 0, 255);
        SDL_RenderClear(native);
        const bool box_drawn = ui.draw(*box_root, error);
        require(box_drawn, error.c_str());
        const auto first_row_pixel = pixel_at(native, 8, 24);
        const auto second_row_pixel = pixel_at(native, 8, 36);
        require(first_row_pixel.g > 230 && first_row_pixel.r < 20 &&
                second_row_pixel.r > 230 && second_row_pixel.g < 20,
            "SDL2 renderer did not draw BoxContainer children in computed rows");

        auto focus_root = std::make_unique<proteus::Control>("TextFocusRoot");
        auto focus_button = std::make_unique<proteus::Button>("FocusButton");
        auto first_edit = std::make_unique<proteus::LineEdit>("FirstEdit");
        auto second_edit = std::make_unique<proteus::LineEdit>("SecondEdit");
        auto* focus_button_ref = focus_button.get();
        auto* first_edit_ref = first_edit.get();
        auto* second_edit_ref = second_edit.get();
        focus_root->add_child(std::move(focus_button));
        focus_root->add_child(std::move(first_edit));
        focus_root->add_child(std::move(second_edit));
        proteus::SceneTree focus_tree(std::move(focus_root));
        SDL_Event key{};
        key.type = SDL_KEYDOWN;
        key.key.keysym.sym = SDLK_TAB;
        require(ui.handle_event(&key, focus_tree, {64, 64}) && first_edit_ref->focused,
                "SDL Tab did not move focus from Button to the first LineEdit");
        key.key.keysym.mod = KMOD_NONE;
        require(ui.handle_event(&key, focus_tree, {64, 64}) && second_edit_ref->focused &&
                !first_edit_ref->focused,
                "SDL Tab did not move focus from the first to the second LineEdit");
        key.key.keysym.mod = KMOD_SHIFT;
        require(ui.handle_event(&key, focus_tree, {64, 64}) && first_edit_ref->focused &&
                !second_edit_ref->focused,
                "SDL Shift+Tab did not move back to the first LineEdit");
        require(ui.handle_event(&key, focus_tree, {64, 64}) && focus_button_ref->focused &&
                !first_edit_ref->focused,
                "SDL Shift+Tab did not move focus from LineEdit to Button");
        key.key.keysym.mod = KMOD_NONE;
        require(ui.handle_event(&key, focus_tree, {64, 64}) && first_edit_ref->focused,
                "SDL Tab did not return focus to the first LineEdit");
        SDL_Event text{};
        text.type = SDL_TEXTINPUT;
        SDL_strlcpy(text.text.text, "A\xC3\xA9" "B", sizeof(text.text.text));
        require(ui.handle_event(&text, focus_tree, {64, 64}) && first_edit_ref->text == "A\xC3\xA9" "B",
                "SDL text input did not populate the focused LineEdit");
        key.key.keysym.sym = SDLK_HOME;
        require(ui.handle_event(&key, focus_tree, {64, 64}), "SDL Home did not move the LineEdit caret");
        key.key.keysym.sym = SDLK_RIGHT;
        require(ui.handle_event(&key, focus_tree, {64, 64}), "SDL Right did not move the LineEdit caret");
        key.key.keysym.sym = SDLK_RIGHT;
        key.key.keysym.mod = KMOD_SHIFT;
        require(ui.handle_event(&key, focus_tree, {64, 64}) && first_edit_ref->selection_active,
                "SDL Shift+Right did not select a UTF-8 code point");
        text = SDL_Event{};
        text.type = SDL_TEXTINPUT;
        SDL_strlcpy(text.text.text, "X", sizeof(text.text.text));
        require(ui.handle_event(&text, focus_tree, {64, 64}) && first_edit_ref->text == "AXB",
                "SDL text input did not replace selected text");
        key.key.keysym.mod = KMOD_NONE;
        key.key.keysym.sym = SDLK_HOME;
        require(ui.handle_event(&key, focus_tree, {64, 64}), "SDL Home failed after text replacement");
        key.key.keysym.sym = SDLK_DELETE;
        require(ui.handle_event(&key, focus_tree, {64, 64}) && first_edit_ref->text == "XB",
                "SDL Delete did not remove the code point after the caret");

        SDL_SetRenderDrawColor(native, 0, 0, 0, 255);
        SDL_RenderClear(native);
        const bool gamepad_drawn = ui.draw_display(*root, proteus::SceneDisplayTarget::WiiUGamePad, error);
        require(gamepad_drawn, error.c_str());
        auto hidden_primary_pixel = pixel_at(native, 12, 12);
        auto gamepad_pixel = pixel_at(native, 44, 44);
        require(hidden_primary_pixel.r < 16 && hidden_primary_pixel.b < 16,
                "GamePad display drew a primary-only button");
        require(gamepad_pixel.b > 240 && gamepad_pixel.r < 16,
                "GamePad display did not draw its own button");

        proteus::AudioStreamPlayer audio("SampleAudio");
        audio.stream.path = std::string(PROTEUS_TEST_ASSET_DIR) + "/audio/sound.wav";
        require(SDL_InitSubSystem(SDL_INIT_AUDIO) == 0, SDL_GetError());
        const bool audio_started = audio.play(error);
        require(audio_started, error.c_str());
        proteus::stop_audio_stream();

        proteus::AudioStreamPlayer routed_audio("UnsupportedRoute");
        routed_audio.output_route.kind = proteus::AudioOutputRouteKind::ControllerSpeaker;
        require(!routed_audio.play(error), "Controller-speaker audio unexpectedly reported support");
        require(error.find("not implemented") != std::string::npos,
                "Unsupported audio route did not explain its limitation");

        proteus::VideoStreamPlayer video("UnavailableVideo");
        const bool video_started = video.play_to_completion(native, error);
        require(!video_started, "VideoStreamPlayer without a decoder unexpectedly succeeded");
        require(error.find("unavailable") != std::string::npos ||
                    error.find("FFmpeg") != std::string::npos,
                "Unavailable video decoder did not provide a useful diagnostic");

        SDL_DestroyRenderer(native);
        SDL_FreeSurface(surface);
        SDL_Quit();
        return 0;
    } catch (const std::exception& exception) {
        std::fprintf(stderr, "%s\n", exception.what());
        if (native) SDL_DestroyRenderer(native);
        if (surface) SDL_FreeSurface(surface);
        SDL_Quit();
        return 1;
    }
}
