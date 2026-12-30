#include <SDL.h>
#include <proteus/core.h>
#include <proteus/sdl2.h>
#include <proteus/sdl2_compat.h>
#include <proteus/image.h>
#include <proteus/mixer.h>
#include <proteus/net.h>
#if PROTEUS_TESTBED_HAS_UI
#include <proteus/scene.hpp>
#include <proteus/ui_sdl2.hpp>
#endif
#if PROTEUS_TESTBED_HAS_SCENE_JSON
#include <proteus/scene_json.hpp>
#endif
#if PROTEUS_TESTBED_HAS_SCENE_GLTF
#include <proteus/scene_gltf_renderer.hpp>
#endif
#if PROTEUS_TESTBED_HAS_GLTF_IMPORT
#include <proteus/gltf_import.hpp>
#endif
#if PROTEUS_TESTBED_HAS_GFX3D
#include <proteus/gfx_sdl2.h>
#endif
#if PROTEUS_TESTBED_HAS_TTF
#include <proteus/ttf.h>
#endif
#if PROTEUS_TESTBED_HAS_VIDEO
#include <proteus/video.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <memory>
#include <sstream>
#include <vector>

typedef struct Options {
    const char *image;
    const char *sound;
    const char *font;
    const char *host;
    const char *video;
    const char *json;
    const char *gltf;
    const char *model;
    const char *scene;
    const char *resource_root;
    int require_input;
    int sample;
    int no_splash;
    int port;
    int frames;
    int menu;
    int platformer;
} Options;

static void usage(const char *program) {
    printf("Usage: %s [--sample] [--menu] [--platformer] [--scene file] [--resource-root dir] [--no-splash] [--image png] [--sound wav|mp3] [--font ttf] [--json file] [--gltf file] [--model obj] [--connect host port] [--video file] [--frames count] [--require-input]\n", program);
}

struct PlatformerState {
    float x = 42.0f;
    float y = 390.0f;
    float velocity_y = 0.0f;
    float camera_x = 0.0f;
    bool grounded = false;
    bool won = false;
    int coins = 0;
    std::array<bool, 6> coin_taken{};
};

static constexpr SDL_Rect platformer_platforms[] = {
    {0, 452, 340, 28}, {390, 400, 145, 24}, {590, 345, 150, 24},
    {810, 390, 150, 24}, {1040, 330, 150, 24}, {1250, 452, 230, 28}
};
static constexpr SDL_Rect platformer_coins[] = {
    {190, 410, 18, 18}, {438, 355, 18, 18}, {650, 300, 18, 18},
    {870, 345, 18, 18}, {1095, 285, 18, 18}, {1340, 410, 18, 18}
};

static void update_platformer(PlatformerState& game, float delta_seconds,
                              float horizontal, bool jump) {
    if (game.won) return;
    const float previous_bottom = game.y + 38.0f;
    const float previous_x = game.x;
    game.x += horizontal * 230.0f * delta_seconds;
    if (game.x < 0.0f) game.x = 0.0f;
    if (jump && game.grounded) {
        game.velocity_y = -520.0f;
        game.grounded = false;
    }
    game.velocity_y += 1450.0f * delta_seconds;
    game.y += game.velocity_y * delta_seconds;
    game.grounded = false;
    for (const auto& platform : platformer_platforms) {
        const bool overlaps_x = game.x + 28.0f > platform.x && game.x < platform.x + platform.w;
        const float new_bottom = game.y + 38.0f;
        if (overlaps_x && game.velocity_y >= 0.0f && previous_bottom <= platform.y && new_bottom >= platform.y) {
            game.y = static_cast<float>(platform.y) - 38.0f;
            game.velocity_y = 0.0f;
            game.grounded = true;
        }
    }
    if (game.y > 620.0f) {
        game.x = previous_x < 1150.0f ? 42.0f : 1250.0f;
        game.y = 370.0f;
        game.velocity_y = 0.0f;
    }
    for (std::size_t i = 0; i < std::size(platformer_coins); ++i) {
        if (game.coin_taken[i]) continue;
        const auto& coin = platformer_coins[i];
        if (game.x < coin.x + coin.w && game.x + 28.0f > coin.x &&
            game.y < coin.y + coin.h && game.y + 38.0f > coin.y) {
            game.coin_taken[i] = true;
            ++game.coins;
        }
    }
    if (game.x >= 1390.0f) game.won = true;
    game.camera_x = std::max(0.0f, std::min(700.0f, game.x - 330.0f));
}

static void draw_platformer(SDL_Renderer* renderer, const PlatformerState& game,
                            int width, int height, SDL_Texture* atlas,
                            float horizontal, Uint32 ticks) {
    SDL_SetRenderDrawColor(renderer, 22, 28, 44, 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, 242, 183, 96, 255);
    SDL_Rect sun{width - 105, 42, 46, 46};
    SDL_RenderFillRect(renderer, &sun);
    SDL_SetRenderDrawColor(renderer, 41, 64, 89, 255);
    SDL_Rect hill_a{100 - static_cast<int>(game.camera_x * 0.22f), 255, 420, 200};
    SDL_Rect hill_b{430 - static_cast<int>(game.camera_x * 0.22f), 220, 560, 240};
    SDL_Rect hill_c{920 - static_cast<int>(game.camera_x * 0.22f), 260, 480, 190};
    for (auto* hill : {&hill_a, &hill_b, &hill_c}) {
        SDL_RenderFillRect(renderer, hill);
    }
    SDL_SetRenderDrawColor(renderer, 102, 191, 143, 255);
    for (const auto& source : platformer_platforms) {
        SDL_Rect platform{source.x - static_cast<int>(game.camera_x), source.y, source.w, source.h};
        SDL_RenderFillRect(renderer, &platform);
        SDL_SetRenderDrawColor(renderer, 180, 227, 167, 255);
        SDL_Rect grass{platform.x, platform.y, platform.w, 5};
        SDL_RenderFillRect(renderer, &grass);
        SDL_SetRenderDrawColor(renderer, 102, 191, 143, 255);
    }
    SDL_SetRenderDrawColor(renderer, 255, 213, 87, 255);
    for (std::size_t i = 0; i < std::size(platformer_coins); ++i) {
        if (game.coin_taken[i]) continue;
        const auto& source = platformer_coins[i];
        SDL_Rect coin{source.x - static_cast<int>(game.camera_x), source.y, source.w, source.h};
        if (atlas) {
            const int frame = static_cast<int>((ticks / 150u) % 4u);
            SDL_Rect atlas_coin{frame * 320, 3 * 320, 320, 320};
            coin.w = coin.h = 28;
            if (SDL_RenderCopy(renderer, atlas, &atlas_coin, &coin) < 0)
                fprintf(stderr, "Coin atlas draw failed: %s\n", SDL_GetError());
        } else {
            SDL_RenderFillRect(renderer, &coin);
        }
    }
    const SDL_Rect goal{1415 - static_cast<int>(game.camera_x), 376, 34, 76};
    SDL_SetRenderDrawColor(renderer, game.won ? 255 : 113, game.won ? 223 : 157, 113, 255);
    SDL_RenderFillRect(renderer, &goal);
    SDL_Rect player{static_cast<int>(game.x - game.camera_x), static_cast<int>(game.y), 28, 38};
    if (atlas) {
        int row = !game.grounded ? 2 : (std::abs(horizontal) > 0.05f ? 1 : 0);
        int frame = row == 0 ? 0 : static_cast<int>((ticks / 110u) % 4u);
        SDL_Rect atlas_player{frame * 320, row * 320, 320, 320};
        player.w = 48;
        player.h = 58;
        player.y -= 20;
        if (SDL_RenderCopy(renderer, atlas, &atlas_player, &player) < 0)
            fprintf(stderr, "Hero atlas draw failed: %s\n", SDL_GetError());
    } else {
        SDL_SetRenderDrawColor(renderer, 226, 95, 91, 255);
        SDL_RenderFillRect(renderer, &player);
        SDL_SetRenderDrawColor(renderer, 255, 223, 193, 255);
        SDL_Rect eye{player.x + (game.velocity_y < 0.0f ? 17 : 18), player.y + 9, 4, 4};
        SDL_RenderFillRect(renderer, &eye);
    }
    SDL_SetRenderDrawColor(renderer, 15, 20, 30, 220);
    SDL_Rect hud{16, 16, 258, 58};
    SDL_RenderFillRect(renderer, &hud);
    SDL_SetRenderDrawColor(renderer, 244, 236, 223, 255);
    SDL_Rect title_bar{28, 28, 166, 5};
    SDL_RenderFillRect(renderer, &title_bar);
    SDL_SetRenderDrawColor(renderer, 255, 213, 87, 255);
    for (int i = 0; i < game.coins; ++i) {
        SDL_Rect mark{30 + i * 27, 43, 12, 12};
        SDL_RenderFillRect(renderer, &mark);
    }
    if (game.won) {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_Rect banner{width / 2 - 110, height / 2 - 24, 220, 48};
        SDL_RenderDrawRect(renderer, &banner);
    }
}

#if PROTEUS_TESTBED_HAS_UI
template<class T>
static T* find_scene_node(proteus::Node& node, const char* name) {
    if (node.name == name) return dynamic_cast<T*>(&node);
    for (const auto& child : node.children())
        if (auto* result = find_scene_node<T>(*child, name)) return result;
    return nullptr;
}
#endif

#if PROTEUS_TESTBED_HAS_SCENE_JSON
static std::unique_ptr<proteus::Node> load_scene_document(const std::string& path,
                                                          const std::string& resource_root,
                                                          std::string& error) {
    SDL_RWops* stream = SDL_RWFromFile(path.c_str(), "rb");
    if (!stream) {
        error = std::string("Cannot open scene document: ") + SDL_GetError();
        return {};
    }
    const Sint64 size = SDL_RWsize(stream);
    if (size < 0 || size > 16 * 1024 * 1024) {
        SDL_RWclose(stream);
        error = "Scene document exceeds the 16 MiB limit or could not be sized";
        return {};
    }
    std::string json(static_cast<size_t>(size), '\0');
    size_t bytes_read = 0;
    while (bytes_read < json.size()) {
        const size_t chunk = SDL_RWread(stream, &json[bytes_read], 1, json.size() - bytes_read);
        if (!chunk) break;
        bytes_read += chunk;
    }
    const int close_result = SDL_RWclose(stream);
    if (bytes_read != json.size() || close_result != 0) {
        error = "Could not read the complete scene document";
        return {};
    }
    return proteus::load_scene_json(json, error, resource_root);
}
#endif

static std::string sample_asset(const char *name) {
#ifdef PROTEUS_TESTBED_ASSET_DIR
    return std::string(PROTEUS_TESTBED_ASSET_DIR) + "/" + name;
#elif defined(__ANDROID__)
    // SDL's Android RWops resolves paths inside the APK asset bundle.
    return std::string("assets/") + name;
#else
    char *base = SDL_GetBasePath();
    std::string path = base ? base : "";
    if (base) SDL_free(base);
    return path + "assets/" + name;
#endif
}

static std::string sample_scene_path() {
#if defined(__ANDROID__)
    return sample_asset("scenes/main.scene.json");
#else
    char* base = SDL_GetBasePath();
    std::string path = base ? base : "";
    if (base) SDL_free(base);
    return path + "scenes/main.scene.json";
#endif
}

#if PROTEUS_TESTBED_HAS_UI
static ProteusInputEvent scene_input_event(const SDL_Event& source) {
    ProteusInputEvent event{};
    switch (source.type) {
    case SDL_KEYDOWN:
    case SDL_KEYUP:
        event.type = source.type == SDL_KEYDOWN ? PROTEUS_INPUT_KEY_DOWN : PROTEUS_INPUT_KEY_UP;
        event.control = static_cast<int32_t>(source.key.keysym.scancode);
        event.modifiers = static_cast<uint32_t>(source.key.keysym.mod);
        event.value = source.key.repeat ? 1.0f : 0.0f;
        event.action = proteus_sdl2_map_key_action(event.control);
        break;
    case SDL_MOUSEBUTTONDOWN:
        event.type = PROTEUS_INPUT_MOUSE_BUTTON_DOWN;
        event.control = source.button.button;
        event.x = static_cast<float>(source.button.x);
        event.y = static_cast<float>(source.button.y);
        break;
    case SDL_FINGERDOWN:
        event.type = PROTEUS_INPUT_TOUCH_DOWN;
        event.device_id = source.tfinger.touchId;
        event.contact_id = source.tfinger.fingerId;
        event.x = source.tfinger.x;
        event.y = source.tfinger.y;
        event.value = source.tfinger.pressure;
        break;
    case SDL_CONTROLLERBUTTONDOWN:
        event.type = PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN;
        event.device_id = source.cbutton.which;
        event.control = source.cbutton.button;
        event.value = 1.0f;
        event.action = proteus_sdl2_map_controller_button_action(event.control);
        break;
    case SDL_JOYBUTTONDOWN:
        event.type = PROTEUS_INPUT_CONTROLLER_BUTTON_DOWN;
        event.device_id = source.jbutton.which;
        event.control = source.jbutton.button;
        event.value = 1.0f;
        event.action = source.jbutton.button == 0 ? PROTEUS_ACTION_ACCEPT
            : source.jbutton.button == 1 ? PROTEUS_ACTION_CANCEL : PROTEUS_ACTION_NONE;
        break;
    case SDL_CONTROLLERAXISMOTION:
        event.type = PROTEUS_INPUT_CONTROLLER_AXIS;
        event.device_id = source.caxis.which;
        event.control = source.caxis.axis;
        event.value = static_cast<float>(source.caxis.value) / 32767.0f;
        event.action = proteus_sdl2_map_controller_axis_action(event.control, source.caxis.value);
        break;
    case SDL_JOYAXISMOTION:
        event.type = PROTEUS_INPUT_CONTROLLER_AXIS;
        event.device_id = source.jaxis.which;
        event.control = source.jaxis.axis;
        event.value = static_cast<float>(source.jaxis.value) / 32767.0f;
        event.action = proteus_sdl2_map_controller_axis_action(event.control, source.jaxis.value);
        break;
    default:
        break;
    }
    return event;
}
#endif

using Matrix4 = std::array<float, 16>;

static Matrix4 multiply(const Matrix4 &a, const Matrix4 &b) {
    Matrix4 result{};
    for (int column = 0; column < 4; ++column)
        for (int row = 0; row < 4; ++row)
            for (int k = 0; k < 4; ++k)
                result[column * 4 + row] += a[k * 4 + row] * b[column * 4 + k];
    return result;
}

static Matrix4 perspective(float aspect) {
    constexpr float near_plane = 0.1f;
    constexpr float far_plane = 50.0f;
    const float f = 1.0f / std::tan(55.0f * 3.14159265358979323846f / 360.0f);
    Matrix4 result{};
    result[0] = f / aspect;
    result[5] = f;
    result[10] = (far_plane + near_plane) / (near_plane - far_plane);
    result[11] = -1.0f;
    result[14] = (2.0f * far_plane * near_plane) / (near_plane - far_plane);
    return result;
}

static Matrix4 sample_cube_transform(float yaw, float pitch, float aspect) {
    Matrix4 scale{};
    scale[0] = scale[5] = scale[10] = 0.72f;
    scale[15] = 1.0f;
    Matrix4 rotate_y{};
    rotate_y[0] = rotate_y[10] = std::cos(yaw);
    rotate_y[2] = -std::sin(yaw);
    rotate_y[8] = std::sin(yaw);
    rotate_y[5] = rotate_y[15] = 1.0f;
    Matrix4 rotate_x{};
    rotate_x[0] = rotate_x[15] = 1.0f;
    rotate_x[5] = rotate_x[10] = std::cos(pitch);
    rotate_x[6] = std::sin(pitch);
    rotate_x[9] = -std::sin(pitch);
    Matrix4 translate{};
    translate[0] = translate[5] = translate[10] = translate[15] = 1.0f;
    translate[12] = 0.82f;
    translate[13] = 0.05f;
    translate[14] = -3.2f;
    const Matrix4 model = multiply(translate, multiply(rotate_y, multiply(rotate_x, scale)));
    return multiply(perspective(aspect), model);
}

static void multiply_color(uint8_t* output, float factor) {
    const float clamped = std::max(0.0f, std::min(1.0f, factor));
    *output = static_cast<uint8_t>(clamped * 255.0f + 0.5f);
}

#if PROTEUS_TESTBED_HAS_GFX3D && PROTEUS_TESTBED_HAS_GLTF_IMPORT
static Matrix4 matrix_from_gltf(const std::array<float, 16>& source) {
    Matrix4 result{};
    std::copy(source.begin(), source.end(), result.begin());
    return result;
}

static bool append_gltf_model(const proteus::gltf::Model& model,
        std::vector<ProteusGfxVertex3D>& vertices, std::vector<uint32_t>& indices) {
    std::vector<Matrix4> world;
    world.reserve(model.nodes.size());
    for (size_t n = 0; n < model.nodes.size(); ++n) {
        const auto local = matrix_from_gltf(model.nodes[n].local_matrix);
        if (model.nodes[n].parent >= 0) {
            const auto parent = static_cast<size_t>(model.nodes[n].parent);
            if (parent >= world.size()) return false;
            world.push_back(multiply(world[parent], local));
        } else world.push_back(local);
        const int32_t mesh_index = model.nodes[n].mesh;
        if (mesh_index < 0) continue;
        if (static_cast<size_t>(mesh_index) >= model.meshes.size()) return false;
        for (const auto& primitive : model.meshes[static_cast<size_t>(mesh_index)].primitives) {
            const auto& surface = primitive.surface;
            if (vertices.size() > UINT32_MAX - surface.positions.size()) return false;
            const uint32_t first_vertex = static_cast<uint32_t>(vertices.size());
            const proteus::gltf::MaterialResource* material = nullptr;
            if (surface.material >= 0 && static_cast<size_t>(surface.material) < model.materials.size())
                material = &model.materials[static_cast<size_t>(surface.material)];
            for (size_t i = 0; i < surface.positions.size(); ++i) {
                const auto& position = surface.positions[i];
                const auto& transform = world.back();
                const float x = transform[0] * position.x + transform[4] * position.y + transform[8] * position.z + transform[12];
                const float y = transform[1] * position.x + transform[5] * position.y + transform[9] * position.z + transform[13];
                const float z = transform[2] * position.x + transform[6] * position.y + transform[10] * position.z + transform[14];
                ProteusGfxVertex3D vertex{};
                vertex.x = x; vertex.y = y; vertex.z = z;
                if (i < surface.uvs.size()) { vertex.u = surface.uvs[i].x; vertex.v = 1.0f - surface.uvs[i].y; }
                const auto color = i < surface.colors.size() ? surface.colors[i] : proteus::Color{};
                const auto base = material ? material->base_color : proteus::Color{};
                multiply_color(&vertex.rgba[0], color.r * base.r);
                multiply_color(&vertex.rgba[1], color.g * base.g);
                multiply_color(&vertex.rgba[2], color.b * base.b);
                multiply_color(&vertex.rgba[3], color.a * base.a);
                vertices.push_back(vertex);
            }
            for (const auto index : surface.indices) indices.push_back(first_vertex + index);
        }
    }
    return !vertices.empty() && !indices.empty();
}
#endif

#if PROTEUS_TESTBED_HAS_GFX3D
static bool parse_obj_index(const std::string &text, int &value) {
    if (text.empty()) return false;
    value = 0;
    for (const unsigned char c : text) {
        if (c < '0' || c > '9' || value > 100000000) return false;
        value = value * 10 + static_cast<int>(c - '0');
    }
    return value > 0;
}

static bool load_obj_mesh(const char *path, std::vector<ProteusGfxVertex3D> &vertices,
                         std::vector<uint32_t> &indices) {
    size_t size = 0;
    auto *raw = static_cast<char *>(SDL_LoadFile(path, &size));
    if (!raw) return false;
    const std::string contents(raw, size);
    SDL_free(raw);
    std::istringstream input(contents);
    std::vector<std::array<float, 3>> positions;
    std::vector<std::array<float, 2>> texcoords;
    std::string line;
    while (std::getline(input, line)) {
        std::istringstream row(line);
        std::string kind;
        row >> kind;
        if (kind == "v") {
            std::array<float, 3> position{};
            if (!(row >> position[0] >> position[1] >> position[2])) return false;
            positions.push_back(position);
        } else if (kind == "vt") {
            std::array<float, 2> texcoord{};
            if (!(row >> texcoord[0] >> texcoord[1])) return false;
            texcoords.push_back(texcoord);
        } else if (kind == "f") {
            std::vector<ProteusGfxVertex3D> face;
            std::string corner;
            while (row >> corner && corner[0] != '#') {
                const auto slash = corner.find('/');
                const auto second_slash = slash == std::string::npos
                    ? std::string::npos : corner.find('/', slash + 1);
                int position_index = 0;
                int texcoord_index = 0;
                if (!parse_obj_index(corner.substr(0, slash), position_index)) return false;
                if (slash != std::string::npos) {
                    const auto uv_text = corner.substr(slash + 1, second_slash == std::string::npos
                        ? std::string::npos : second_slash - slash - 1);
                    if (!uv_text.empty() && !parse_obj_index(uv_text, texcoord_index)) return false;
                }
                if (position_index <= 0 || static_cast<size_t>(position_index) > positions.size() ||
                    texcoord_index < 0 || static_cast<size_t>(texcoord_index) > texcoords.size()) return false;
                ProteusGfxVertex3D vertex{};
                const auto &p = positions[static_cast<size_t>(position_index - 1)];
                vertex.x = p[0]; vertex.y = p[1]; vertex.z = p[2];
                if (texcoord_index > 0) {
                    const auto &uv = texcoords[static_cast<size_t>(texcoord_index - 1)];
                    vertex.u = uv[0]; vertex.v = 1.0f - uv[1];
                }
                vertex.rgba[0] = vertex.rgba[1] = vertex.rgba[2] = vertex.rgba[3] = 255;
                face.push_back(vertex);
            }
            if (face.size() < 3) return false;
            for (size_t i = 1; i + 1 < face.size(); ++i) {
                for (const auto corner_index : {size_t(0), i, i + 1}) {
                    indices.push_back(static_cast<uint32_t>(vertices.size()));
                    vertices.push_back(face[corner_index]);
                }
            }
        }
    }
    return !vertices.empty() && !indices.empty();
}
#endif

static int parse_options(int argc, char **argv, Options *options) {
    int i;
    options->port = 0;
    options->frames = 0;
    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            usage(argv[0]);
            return 1;
        } else if (strcmp(argv[i], "--sample") == 0) {
            options->sample = 1;
        } else if (strcmp(argv[i], "--menu") == 0) {
            options->menu = 1;
        } else if (strcmp(argv[i], "--platformer") == 0) {
            options->platformer = 1;
            options->sample = 1;
            options->no_splash = 1;
        } else if (strcmp(argv[i], "--scene") == 0 && i + 1 < argc) {
            options->scene = argv[++i];
        } else if (strcmp(argv[i], "--resource-root") == 0 && i + 1 < argc) {
            options->resource_root = argv[++i];
        } else if (strcmp(argv[i], "--no-splash") == 0) {
            options->no_splash = 1;
        } else if (strcmp(argv[i], "--image") == 0 && i + 1 < argc) {
            options->image = argv[++i];
        } else if (strcmp(argv[i], "--sound") == 0 && i + 1 < argc) {
            options->sound = argv[++i];
        } else if (strcmp(argv[i], "--font") == 0 && i + 1 < argc) {
            options->font = argv[++i];
        } else if (strcmp(argv[i], "--connect") == 0 && i + 2 < argc) {
            options->host = argv[++i];
            options->port = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--video") == 0 && i + 1 < argc) {
            options->video = argv[++i];
        } else if (strcmp(argv[i], "--json") == 0 && i + 1 < argc) {
            options->json = argv[++i];
        } else if (strcmp(argv[i], "--gltf") == 0 && i + 1 < argc) {
            options->gltf = argv[++i];
        } else if (strcmp(argv[i], "--model") == 0 && i + 1 < argc) {
            options->model = argv[++i];
        } else if (strcmp(argv[i], "--require-input") == 0) {
            options->require_input = 1;
        } else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
            options->frames = atoi(argv[++i]);
            if (options->frames < 1) return -1;
        } else {
            fprintf(stderr, "Invalid option: %s\n", argv[i]);
            usage(argv[0]);
            return -1;
        }
    }
    if (options->require_input && !options->frames) {
        fprintf(stderr, "--require-input needs a finite --frames count\n");
        return -1;
    }
    return 0;
}

#if PROTEUS_TESTBED_HAS_SCENE_JSON
static int proteus_testbed_json(const char *path) {
    std::string error;
#if defined(__ANDROID__)
    const std::string resource_root;
#else
    char* base_path = SDL_GetBasePath();
    const std::string resource_root = base_path ? base_path : "";
    if (base_path) SDL_free(base_path);
#endif
    auto scene = load_scene_document(path, resource_root, error);
    if (!scene) {
        fprintf(stderr, "Scene JSON load failed: %s (%s)\n", path, error.c_str());
        return 1;
    }
    printf("Scene JSON loaded: %s (root %s)\n", path, scene->class_name());
    return 0;
}
#endif
int main(int argc, char **argv) {
    printf("Proteus Engine %s\n", proteus_version());
    Options options{};
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    SDL_Texture *image_texture = nullptr;
    SDL_Texture *gltf_texture = nullptr;
    SDL_Texture *font_texture = nullptr;
    SDL_Texture *splash_texture = nullptr;
    SDL_Texture *hero_atlas_texture = nullptr;
    SDL_Event event;
    SDL_Joystick *joystick = nullptr;
#if PROTEUS_TESTBED_HAS_GFX3D
    std::vector<ProteusGfxVertex3D> model_vertices;
    std::vector<uint32_t> model_indices;
#endif
#if PROTEUS_TESTBED_HAS_GLTF_IMPORT
    proteus::gltf::Model gltf_model;
#endif
    float yaw_offset = 0.0f, pitch_offset = 0.0f;
    int observed_input = 0;
    ProteusImage image{0, 0, nullptr};
    ProteusImage gltf_image{0, 0, nullptr};
    ProteusImage splash_image{0, 0, nullptr};
    ProteusImage hero_atlas_image{0, 0, nullptr};
    ProteusImage rendered_text{0, 0, nullptr};
    int mixer_open = 0;
    SDL_AudioDeviceID audio_device = 0;
    SDL_AudioSpec wav_spec{};
    Uint8 *wav_buffer = nullptr;
    Uint32 wav_length = 0;
    int ttf_open = 0;
#if PROTEUS_TESTBED_HAS_UI
    std::unique_ptr<proteus::SceneTree> menu_tree;
    std::unique_ptr<proteus::Sdl2UiRenderer> ui_renderer;
    bool menu_active = false;
#endif
#if PROTEUS_TESTBED_HAS_SCENE_GLTF
    ProteusGfxDevice *scene_gfx_device = nullptr;
    std::unique_ptr<proteus::SceneGltfRenderer> scene_gltf_renderer;
#endif
    int network_open = 0;
    int failed = 0;
    int running = 1;
    int frame = 0;
    PlatformerState platformer;
#if PROTEUS_TESTBED_HAS_UI
    proteus::AudioStreamPlayer jump_audio;
#endif
    bool platformer_jump_requested = false;
    float platformer_touch_axis = 0.0f;
    Uint32 platformer_last_ticks = SDL_GetTicks();
    Uint32 splash_end = 0;
    std::string default_image_path, default_sound_path, default_font_path, default_model_path;
    std::string default_json_path, default_gltf_path;
    std::string gltf_texture_path;
    int parsed = parse_options(argc, argv, &options);

    if (parsed > 0) return 0;
    if (parsed < 0) return 2;
    // A packaged project launched by a homebrew launcher or desktop shortcut
    // has no command-line arguments. Start with the declared sample UI scene
    // so a successful export has a visible, usable first frame.
    if (argc <= 1) options.menu = 1;
#if !PROTEUS_TESTBED_HAS_UI
    if (options.menu) {
        fprintf(stderr, "Main menu requested, but this Engine install has no proteus-ui-sdl2 target\n");
        return 1;
    }
#endif

    printf("Proteus game testbed features: SDL2 window/input");
#if PROTEUS_TESTBED_HAS_GFX3D
    printf(", Proteus indexed 3D geometry");
#endif
#if PROTEUS_TESTBED_HAS_IMAGE
    printf(", SDL2_image");
#endif
#if PROTEUS_TESTBED_HAS_MIXER
    printf(", SDL2_mixer/WAV audio");
#else
    printf(", SDL2 WAV audio");
#endif
#if PROTEUS_TESTBED_HAS_TTF
    printf(", SDL2_ttf");
#endif
#if PROTEUS_TESTBED_HAS_NET
    printf(", SDL2_net");
#endif
#if PROTEUS_TESTBED_HAS_VIDEO
    printf(", FFmpeg video");
#endif
    putchar('\n');

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "Window/input initialization failed: %s\n", SDL_GetError());
        return 1;
    }
    if (argc <= 1 || options.sample) {
#if PROTEUS_TESTBED_HAS_GFX3D && !PROTEUS_TESTBED_HAS_GLTF_IMPORT
        default_model_path = sample_asset("models/model.obj");
        options.model = default_model_path.c_str();
#endif
#if PROTEUS_TESTBED_HAS_IMAGE
        default_image_path = sample_asset("images/mascot.png");
        options.image = default_image_path.c_str();
#endif
        default_sound_path = sample_asset("audio/music.wav");
        if (!options.menu) options.sound = default_sound_path.c_str();
#if PROTEUS_TESTBED_HAS_SCENE_JSON
        default_json_path = sample_scene_path();
        options.json = default_json_path.c_str();
#endif
#if PROTEUS_TESTBED_HAS_GLTF_IMPORT
        default_gltf_path = sample_asset("models/model.gltf");
        options.gltf = default_gltf_path.c_str();
#endif
#if PROTEUS_TESTBED_HAS_TTF
        default_font_path = sample_asset("fonts/DejaVuSans.ttf");
        options.font = default_font_path.c_str();
#endif
    }
#if PROTEUS_TESTBED_HAS_GFX3D
    if (options.model) {
        if (!load_obj_mesh(options.model, model_vertices, model_indices)) {
            fprintf(stderr, "OBJ model load failed: %s\n", options.model);
            failed = 1;
        } else {
            printf("OBJ model loaded: %s (%lu triangles)\n", options.model,
                   static_cast<unsigned long>(model_indices.size() / 3));
        }
    }
#else
    if (options.model) fprintf(stderr, "OBJ rendering unavailable: this Engine install has no SDL2 geometry target\n");
#endif
    window = SDL_CreateWindow("Proteus Engine Game Testbed",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 480,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_SHOWN);
    if (!window) {
        fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    renderer = static_cast<SDL_Renderer *>(proteus_sdl2_create_renderer(window));
    if (!renderer) {
        fprintf(stderr, "Renderer creation failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_RendererInfo renderer_info{};
    if (SDL_GetRendererInfo(renderer, &renderer_info) == 0)
        printf("Renderer: %s (%s)\n", renderer_info.name,
               renderer_info.flags & SDL_RENDERER_ACCELERATED ? "reports acceleration" : "software or unreported acceleration");
    printf("Platform: %s | Proteus Engine: %s\n", SDL_GetPlatform(), proteus_version());
#if PROTEUS_TESTBED_HAS_IMAGE
    if (!options.no_splash) {
        const std::string splash_path = sample_asset("icon.png");
        if (proteus_image_load(splash_path.c_str(), &splash_image) == 0) {
            splash_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                SDL_TEXTUREACCESS_STATIC, splash_image.width, splash_image.height);
            if (splash_texture && SDL_UpdateTexture(splash_texture, nullptr, splash_image.rgba,
                    splash_image.width * 4) == 0 &&
                SDL_SetTextureBlendMode(splash_texture, SDL_BLENDMODE_BLEND) == 0) {
                splash_end = SDL_GetTicks() + 1400;
                printf("Proteus startup splash loaded: %s\n", splash_path.c_str());
            } else {
                if (splash_texture) SDL_DestroyTexture(splash_texture);
                splash_texture = nullptr;
                fprintf(stderr, "Startup splash texture unavailable: %s\n", SDL_GetError());
            }
        } else {
            fprintf(stderr, "Startup splash image unavailable: %s\n", proteus_image_error());
        }
    }
#endif
    if (options.platformer) {
#if PROTEUS_TESTBED_HAS_IMAGE
        const std::string atlas_path = sample_asset("images/hero-atlas.png");
        if (proteus_image_load(atlas_path.c_str(), &hero_atlas_image) == 0 &&
            hero_atlas_image.width == 1280 && hero_atlas_image.height == 1280) {
            hero_atlas_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                SDL_TEXTUREACCESS_STATIC, hero_atlas_image.width, hero_atlas_image.height);
            if (!hero_atlas_texture || SDL_UpdateTexture(hero_atlas_texture, nullptr,
                    hero_atlas_image.rgba, hero_atlas_image.width * 4) != 0 ||
                SDL_SetTextureBlendMode(hero_atlas_texture, SDL_BLENDMODE_BLEND) != 0) {
                if (hero_atlas_texture) SDL_DestroyTexture(hero_atlas_texture);
                hero_atlas_texture = nullptr;
                fprintf(stderr, "Platformer atlas upload failed: %s\n", SDL_GetError());
            } else {
                printf("Platformer 4x4 sprite atlas loaded: %s\n", atlas_path.c_str());
            }
        } else {
            fprintf(stderr, "Platformer atlas unavailable or has unexpected dimensions; primitive fallback enabled (%s)\n",
                hero_atlas_image.rgba ? "expected 1280x1280" : proteus_image_error());
        }
#endif
    }
    if (SDL_InitSubSystem(SDL_INIT_JOYSTICK) == 0) {
        if (SDL_NumJoysticks() > 0) joystick = SDL_JoystickOpen(0);
    } else {
        fprintf(stderr, "Joystick subsystem unavailable: %s\n", SDL_GetError());
    }
    if (options.json) {
#if PROTEUS_TESTBED_HAS_SCENE_JSON
        failed |= proteus_testbed_json(options.json);
#else
        fprintf(stderr, "Scene JSON support is unavailable in this Engine profile\n");
        failed = 1;
#endif
    }
#if PROTEUS_TESTBED_HAS_GLTF_IMPORT
    if (options.gltf) {
        std::string import_error;
        if (!proteus::gltf::load(options.gltf, gltf_model, import_error)) {
            fprintf(stderr, "glTF import failed: %s (%s)\n", options.gltf, import_error.c_str());
            failed = 1;
        } else {
            for (const auto& warning : gltf_model.warnings)
                fprintf(stderr, "glTF import warning: %s\n", warning.c_str());
#if PROTEUS_TESTBED_HAS_GFX3D
            if (!append_gltf_model(gltf_model, model_vertices, model_indices)) {
                fprintf(stderr, "glTF scene has no supported triangle mesh to render\n");
                failed = 1;
            } else {
                printf("glTF imported: %s (%lu nodes, %lu meshes, %lu triangles)\n", options.gltf,
                    static_cast<unsigned long>(gltf_model.nodes.size()),
                    static_cast<unsigned long>(gltf_model.meshes.size()),
                    static_cast<unsigned long>(model_indices.size() / 3));
            }
            for (const auto& material : gltf_model.materials) {
                if (!material.base_color_image.empty()) { gltf_texture_path = material.base_color_image; break; }
            }
#else
            printf("glTF parsed: %s (%lu nodes, %lu meshes; renderer unavailable)\n", options.gltf,
                static_cast<unsigned long>(gltf_model.nodes.size()),
                static_cast<unsigned long>(gltf_model.meshes.size()));
#endif
        }
    }
#else
    if (options.gltf) { fprintf(stderr, "glTF import requires Proteus::proteus-gltf\n"); failed = 1; }
#endif

    if (options.image) {
#if PROTEUS_TESTBED_HAS_IMAGE
        if (proteus_image_load(options.image, &image) != 0) {
            fprintf(stderr, "Image load failed: %s\n", proteus_image_error());
            failed = 1;
        } else {
            printf("Image loaded: %dx%d RGBA\n", image.width, image.height);
            if (renderer) {
                image_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                    SDL_TEXTUREACCESS_STATIC, image.width, image.height);
                if (!image_texture || SDL_UpdateTexture(image_texture, nullptr, image.rgba,
                    image.width * 4) != 0) {
                    fprintf(stderr, "Image texture upload failed: %s\n", SDL_GetError());
                    failed = 1;
                }
            }
        }
#else
        fprintf(stderr, "Image test requested, but this Proteus Engine build has no SDL2_image target\n");
        failed = 1;
#endif
    }

#if PROTEUS_TESTBED_HAS_GLTF_IMPORT && PROTEUS_TESTBED_HAS_IMAGE
    if (!gltf_texture_path.empty()) {
        if (options.image && gltf_texture_path == options.image) {
            gltf_texture = image_texture;
        } else if (proteus_image_load(gltf_texture_path.c_str(), &gltf_image) != 0) {
            fprintf(stderr, "glTF base-color image load failed: %s (%s)\n",
                    gltf_texture_path.c_str(), proteus_image_error());
            failed = 1;
        } else {
            gltf_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                SDL_TEXTUREACCESS_STATIC, gltf_image.width, gltf_image.height);
            if (!gltf_texture || SDL_UpdateTexture(gltf_texture, nullptr, gltf_image.rgba,
                    gltf_image.width * 4) != 0) {
                fprintf(stderr, "glTF base-color image upload failed: %s\n", SDL_GetError());
                failed = 1;
            }
        }
    }
#endif

    if (options.font) {
#if PROTEUS_TESTBED_HAS_TTF
        char label[256];
        snprintf(label, sizeof(label), "Proteus Engine %s | %s | %s",
                 proteus_version(), SDL_GetPlatform(),
                 renderer_info.name ? renderer_info.name : "SDL2 renderer");
        if (proteus_ttf_open(options.font, 18) != 0) {
            fprintf(stderr, "Font open failed: %s\n", proteus_ttf_error());
            failed = 1;
        } else {
            ttf_open = 1;
            if (proteus_ttf_render(label, &rendered_text) != 0) {
                fprintf(stderr, "Font rendering failed: %s\n", proteus_ttf_error());
                failed = 1;
            } else if (renderer) {
                font_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                    SDL_TEXTUREACCESS_STATIC, rendered_text.width, rendered_text.height);
                if (!font_texture || SDL_UpdateTexture(font_texture, nullptr, rendered_text.rgba,
                    rendered_text.width * 4) != 0) {
                    fprintf(stderr, "Font texture upload failed: %s\n", SDL_GetError());
                    failed = 1;
                } else {
                    printf("Font rendered: %dx%d (%s)\n", rendered_text.width,
                           rendered_text.height, options.font);
                }
            }
        }
#else
        fprintf(stderr, "Font test requested, but this Engine build has no SDL2_ttf target\n");
        failed = 1;
#endif
    }

    if (options.sound && !options.menu) {
        int sound_started = 0;
#if PROTEUS_TESTBED_HAS_MIXER
        if (proteus_mixer_open(44100, 2, 2048) != 0) {
            fprintf(stderr, "SDL2_mixer unavailable; trying SDL2 WAV playback: %s\n", proteus_mixer_error());
        } else {
            mixer_open = 1;
            const char *extension = strrchr(options.sound, '.');
            int result = extension && SDL_strcasecmp(extension, ".mp3") == 0
                ? proteus_mixer_play_mp3(options.sound) : proteus_mixer_play(options.sound);
            if (result != 0) {
                fprintf(stderr, "Sound playback failed: %s\n", proteus_mixer_error());
            } else {
                sound_started = 1;
                printf("Sound playback started: %s\n", options.sound);
            }
        }
#endif
        if (!sound_started) {
            const char *extension = strrchr(options.sound, '.');
            if (extension && SDL_strcasecmp(extension, ".mp3") == 0) {
                fprintf(stderr, "MP3 playback requires SDL2_mixer with an MP3 decoder\n");
                failed = 1;
            } else if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0 ||
                       !SDL_LoadWAV(options.sound, &wav_spec, &wav_buffer, &wav_length)) {
                fprintf(stderr, "WAV load/audio initialization failed: %s\n", SDL_GetError());
                failed = 1;
            } else {
                audio_device = SDL_OpenAudioDevice(nullptr, 0, &wav_spec, nullptr, 0);
                if (!audio_device || SDL_QueueAudio(audio_device, wav_buffer, wav_length) != 0) {
                    fprintf(stderr, "WAV playback failed: %s\n", SDL_GetError());
                    failed = 1;
                } else {
                    SDL_PauseAudioDevice(audio_device, 0);
                    printf("WAV playback started through SDL2: %s\n", options.sound);
                }
                SDL_FreeWAV(wav_buffer);
                wav_buffer = nullptr;
            }
        }
    }

    if (options.host) {
#if PROTEUS_TESTBED_HAS_NET
        if (proteus_net_init() != 0) {
            fprintf(stderr, "Network initialization failed: %s\n", proteus_net_error());
            failed = 1;
        } else {
            network_open = 1;
            if (proteus_net_connect(options.host, options.port) != 0) {
                fprintf(stderr, "TCP connection failed: %s\n", proteus_net_error());
                failed = 1;
            } else {
                printf("TCP connection succeeded: %s:%d\n", options.host, options.port);
            }
        }
#else
        fprintf(stderr, "Network test requested, but this Proteus Engine build has no SDL2_net target\n");
        failed = 1;
#endif
    }

    if (options.video) {
#if PROTEUS_TESTBED_HAS_VIDEO
        if (!renderer) {
            fprintf(stderr, "Video playback requires an SDL_Renderer\n");
            failed = 1;
        } else if (proteus_video_play(options.video, renderer) != 0) {
            fprintf(stderr, "Video playback failed: %s\n", proteus_video_error());
            failed = 1;
        }
#else
        fprintf(stderr, "Video test requested, but FFmpeg video support is not enabled for this build\n");
        failed = 1;
#endif
    }

#if PROTEUS_TESTBED_HAS_UI
    if (options.menu) {
        std::unique_ptr<proteus::Node> root;
#if PROTEUS_TESTBED_HAS_SCENE_JSON
#if defined(__ANDROID__)
        const std::string base;
#else
        char* base_path = SDL_GetBasePath();
        const std::string base = base_path ? base_path : "";
        if (base_path) SDL_free(base_path);
#endif
        const std::string scene_path = options.scene ? options.scene : sample_scene_path();
        const std::string resource_root = options.resource_root ? options.resource_root : base;
        std::string scene_error;
        root = load_scene_document(scene_path, resource_root, scene_error);
        if (!root) {
            fprintf(stderr, "Could not load menu scene '%s': %s\n", scene_path.c_str(), scene_error.c_str());
            failed = 1;
        }
#else
        root = std::make_unique<proteus::Node>("MainMenu");
        auto logo = std::make_unique<proteus::TextureRect>("ProteusLogo");
        logo->texture_path = sample_asset("images/mascot.png");
        logo->position = proteus::make_vector2(330, 28);
        logo->size = proteus::make_vector2(140, 140);
        root->add_child(std::move(logo));
        auto audio = std::make_unique<proteus::AudioStreamPlayer>("MenuMusic");
        audio->stream.path = options.sound ? options.sound : sample_asset("audio/music.wav");
        audio->autoplay = true;
        root->add_child(std::move(audio));
        auto start = std::make_unique<proteus::Button>("StartButton");
        start->text = "Start";
        auto name = std::make_unique<proteus::LineEdit>("PlayerName");
        name->placeholder = "Player name";
        name->position = proteus::make_vector2(260, 195);
        name->size = proteus::make_vector2(280, 44);
        name->max_length = 32;
        root->add_child(std::move(name));
        auto music_enabled = std::make_unique<proteus::CheckBox>("MusicEnabled");
        music_enabled->text = "Music enabled";
        music_enabled->checked = true;
        music_enabled->position = proteus::make_vector2(280, 244);
        music_enabled->size = proteus::make_vector2(240, 32);
        root->add_child(std::move(music_enabled));
        start->position = proteus::make_vector2(280, 284);
        start->size = proteus::make_vector2(240, 54);
        root->add_child(std::move(start));
        auto exit = std::make_unique<proteus::Button>("ExitButton");
        exit->text = "Exit";
        exit->position = proteus::make_vector2(280, 348);
        exit->size = proteus::make_vector2(240, 54);
        root->add_child(std::move(exit));
#endif
        proteus::Button* scene_start = root ? find_scene_node<proteus::Button>(*root, "StartButton") : nullptr;
        proteus::Button* scene_exit = root ? find_scene_node<proteus::Button>(*root, "ExitButton") : nullptr;
        proteus::AudioStreamPlayer* menu_audio = root ? find_scene_node<proteus::AudioStreamPlayer>(*root, "MenuMusic") : nullptr;
        if (!root || !scene_start || !scene_exit) {
            if (root) fprintf(stderr, "Menu scene requires Button nodes named StartButton and ExitButton\n");
            failed = 1;
        } else {
            if (options.sound && menu_audio) menu_audio->stream.path = options.sound;
            if (root->signal_connections.empty()) {
                root->signal_connections.push_back({"StartButton", "pressed", ".", "start_game"});
                root->signal_connections.push_back({"ExitButton", "pressed", ".", "exit_game"});
                root->signal_connections.push_back({"PlayerName", "text_submitted", ".", "save_player_name"});
                root->signal_connections.push_back({"MusicEnabled", "toggled", ".", "set_music_enabled"});
            }
            menu_tree = std::make_unique<proteus::SceneTree>(std::move(root));
            menu_tree->bind_method(".", "start_game", [&]() {
                menu_active = false;
                options.platformer = 1;
                platformer = PlatformerState{};
                platformer_last_ticks = SDL_GetTicks();
                observed_input = 1;
            });
            menu_tree->bind_method(".", "exit_game", [&]() { running = 0; observed_input = 1; });
            menu_tree->bind_method(".", "save_player_name", [&](const std::string& player_name) {
                printf("Player name submitted: %s\n", player_name.c_str());
                observed_input = 1;
            });
            menu_tree->bind_method(".", "set_music_enabled", [&](bool enabled) {
                std::string audio_error;
                if (!enabled) {
                    proteus::stop_audio_stream();
                    printf("Sample menu music disabled\n");
                } else if (menu_audio && proteus::play_audio_stream(*menu_audio, audio_error)) {
                    printf("Sample menu music enabled\n");
                } else {
                    fprintf(stderr, "Could not enable sample menu music: %s\n", audio_error.c_str());
                }
                observed_input = 1;
            });
            std::string signal_error;
            if (!menu_tree->connect_scene_signals(signal_error)) {
                fprintf(stderr, "Main menu signal setup failed: %s\n", signal_error.c_str());
                failed = 1;
            }
            scene_start = find_scene_node<proteus::Button>(*menu_tree->root(), "StartButton");
            if (scene_start) scene_start->focused = true;
            ui_renderer = std::make_unique<proteus::Sdl2UiRenderer>(renderer);
#if PROTEUS_TESTBED_HAS_SCENE_GLTF
            if (find_scene_node<proteus::MeshInstance3D>(*menu_tree->root(), "SampleMesh")) {
                if (proteus_gfx_create_sdl2(renderer, &scene_gfx_device) != PROTEUS_GFX_OK) {
                    fprintf(stderr, "Could not create SceneGltfRenderer graphics device\n");
                    failed = 1;
                } else {
                    scene_gltf_renderer = std::make_unique<proteus::SceneGltfRenderer>(scene_gfx_device);
                }
            }
#endif
            std::string ui_error;
            if (!ui_renderer->set_font(options.font ? options.font : sample_asset("fonts/DejaVuSans.ttf"), 24, ui_error)) {
                fprintf(stderr, "Main menu font setup failed: %s\n", ui_error.c_str());
                failed = 1;
            } else {
                menu_active = true;
#if PROTEUS_TESTBED_HAS_SCENE_JSON
                printf("Sample main menu loaded from the Proteus scene document\n");
#else
                printf("Sample main menu created from Proteus NodeUI, TextureRect, and Button nodes\n");
#endif
                if (menu_audio && menu_audio->autoplay && !menu_audio->stream.path.empty()) {
                    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0 ||
                        !proteus::play_audio_stream(*menu_audio, ui_error))
                        fprintf(stderr, "Main menu audio unavailable: %s\n", ui_error.empty() ? SDL_GetError() : ui_error.c_str());
                    else
                        printf("Sample menu WAV audio started\n");
                }
            }
        }
    }
#endif
#if PROTEUS_TESTBED_HAS_UI
    jump_audio.stream.path = sample_asset("audio/jump.wav");
#endif

    while (running) {
        while (SDL_PollEvent(&event)) {
#if PROTEUS_TESTBED_HAS_UI
            const ProteusInputEvent scene_event = scene_input_event(event);
            if (menu_active && ui_renderer && menu_tree) {
                int width = 800, height = 480;
                SDL_GetRendererOutputSize(renderer, &width, &height);
                ui_renderer->handle_event(&event, *menu_tree,
                    proteus::make_vector2(static_cast<float>(width), static_cast<float>(height)));
            }
#endif
            if (event.type == SDL_QUIT ||
                (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE))
                running = 0;
            if (!options.platformer && event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_LEFT) yaw_offset -= 0.12f;
            if (!options.platformer && event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_RIGHT) yaw_offset += 0.12f;
            if (!options.platformer && event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_UP) pitch_offset -= 0.12f;
            if (!options.platformer && event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_DOWN) pitch_offset += 0.12f;
            if (options.platformer && event.type == SDL_KEYDOWN &&
                (event.key.keysym.sym == SDLK_SPACE || event.key.keysym.sym == SDLK_w || event.key.keysym.sym == SDLK_UP))
                platformer_jump_requested = true;
            if (options.platformer && event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT)
                platformer_jump_requested = true;
            if (options.platformer && (event.type == SDL_FINGERDOWN || event.type == SDL_FINGERMOTION)) {
                platformer_touch_axis = event.tfinger.x < 0.34f ? -1.0f : (event.tfinger.x > 0.66f ? 1.0f : 0.0f);
                if (event.type == SDL_FINGERDOWN && event.tfinger.y < 0.55f) platformer_jump_requested = true;
            }
            if (options.platformer && event.type == SDL_FINGERUP) platformer_touch_axis = 0.0f;
            if (options.platformer && event.type == SDL_JOYBUTTONDOWN && event.jbutton.button == 0)
                platformer_jump_requested = true;
#if PROTEUS_TESTBED_HAS_UI
            if (menu_active && scene_event.type != PROTEUS_INPUT_NONE) {
                int width = 800, height = 480;
                SDL_GetRendererOutputSize(renderer, &width, &height);
                menu_tree->dispatch_input(scene_event, proteus::make_vector2(static_cast<float>(width), static_cast<float>(height)));
            }
#endif
            if (event.type == SDL_JOYDEVICEADDED && !joystick)
                joystick = SDL_JoystickOpen(event.jdevice.which);
            if (event.type == SDL_JOYDEVICEREMOVED && joystick &&
                SDL_JoystickInstanceID(joystick) == event.jdevice.which) {
                SDL_JoystickClose(joystick);
                joystick = nullptr;
            }
            if (!observed_input && (event.type == SDL_KEYDOWN || event.type == SDL_MOUSEBUTTONDOWN ||
                event.type == SDL_FINGERDOWN || event.type == SDL_JOYBUTTONDOWN ||
                (event.type == SDL_JOYAXISMOTION && (event.jaxis.value > 16000 || event.jaxis.value < -16000)))) {
                observed_input = 1;
                printf("Input event observed: %u\n", (unsigned)event.type);
            }
        }
        if (options.platformer && renderer) {
            const Uint32 now = SDL_GetTicks();
            const float delta = std::min(0.05f, static_cast<float>(now - platformer_last_ticks) / 1000.0f);
            platformer_last_ticks = now;
            const Uint8* keys = SDL_GetKeyboardState(nullptr);
            float horizontal = platformer_touch_axis;
            if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) horizontal = 1.0f;
            else if (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]) horizontal = -1.0f;
            if (joystick && SDL_JoystickNumAxes(joystick) > 0) {
                const Sint16 axis = SDL_JoystickGetAxis(joystick, 0);
                if (axis > 7000 || axis < -7000) horizontal = static_cast<float>(axis) / 32767.0f;
            }
            if (joystick && SDL_JoystickNumButtons(joystick) > 0 && SDL_JoystickGetButton(joystick, 0))
                platformer_jump_requested = true;
            const bool play_jump = platformer_jump_requested && platformer.grounded;
            update_platformer(platformer, delta, horizontal, platformer_jump_requested);
#if PROTEUS_TESTBED_HAS_UI
            if (play_jump) {
                std::string audio_error;
                if (proteus::play_audio_stream(jump_audio, audio_error))
                    printf("Platformer jump sound played\n");
                else
                    fprintf(stderr, "Platformer jump sound unavailable: %s\n", audio_error.c_str());
            }
#endif
            platformer_jump_requested = false;
            int width = 800, height = 480;
            SDL_GetRendererOutputSize(renderer, &width, &height);
            draw_platformer(renderer, platformer, width, height, hero_atlas_texture,
                            horizontal, now);
            SDL_RenderPresent(renderer);
            ++frame;
            if (options.frames && frame >= options.frames) running = 0;
            SDL_Delay(8);
            continue;
        }
        if (renderer) {
#if PROTEUS_TESTBED_HAS_UI
            if (menu_active && ui_renderer) {
                if (SDL_SetRenderDrawColor(renderer, 17, 19, 23, 255) < 0 || SDL_RenderClear(renderer) < 0) {
                    fprintf(stderr, "Main menu clear failed: %s\n", SDL_GetError());
                    failed = 1;
                    break;
                }
                std::string ui_error;
                if (!ui_renderer->draw(*menu_tree->root(), ui_error)) {
                    fprintf(stderr, "Main menu render failed: %s\n", ui_error.c_str());
                    failed = 1;
                    break;
                }
                SDL_RenderPresent(renderer);
                ++frame;
                if (options.frames && frame >= options.frames) running = 0;
                SDL_Delay(16);
                continue;
            }
#endif
            const bool showing_splash = splash_texture && SDL_GetTicks() < splash_end;
            int output_width = 800, output_height = 480;
            if (showing_splash) SDL_GetRendererOutputSize(renderer, &output_width, &output_height);
            if (SDL_SetRenderDrawColor(renderer, showing_splash ? 17 : 24,
                    showing_splash ? 19 : (observed_input ? 80 : 32),
                    showing_splash ? 23 : 48, 255) < 0 ||
                SDL_RenderClear(renderer) < 0) {
                fprintf(stderr, "Frame rendering failed: %s\n", SDL_GetError());
                failed = 1;
                break;
            }
            if (showing_splash) {
                const float scale = std::min(300.0f / splash_image.width,
                    300.0f / splash_image.height);
                const int width = static_cast<int>(splash_image.width * scale);
                const int height = static_cast<int>(splash_image.height * scale);
                SDL_Rect destination{(output_width - width) / 2,
                    (output_height - height) / 2 - 14, width, height};
                if (SDL_RenderCopy(renderer, splash_texture, nullptr, &destination) < 0) {
                    fprintf(stderr, "Startup splash drawing failed: %s\n", SDL_GetError());
                    failed = 1;
                    break;
                }
            } else if (image_texture) {
                const float scale = std::min(256.0f / image.width, 256.0f / image.height);
                SDL_Rect destination{24, 24, static_cast<int>(image.width * scale),
                                     static_cast<int>(image.height * scale)};
                if (SDL_RenderCopy(renderer, image_texture, nullptr, &destination) < 0) {
                    fprintf(stderr, "Image drawing failed: %s\n", SDL_GetError());
                    failed = 1;
                    break;
                }
            }
            if (font_texture) {
                SDL_Rect destination = showing_splash
                    ? SDL_Rect{(output_width - rendered_text.width) / 2, output_height - 50,
                               rendered_text.width, rendered_text.height}
                    : SDL_Rect{24, 310, rendered_text.width, rendered_text.height};
                if (SDL_RenderCopy(renderer, font_texture, nullptr, &destination) < 0) {
                    fprintf(stderr, "Font rendering to window failed: %s\n", SDL_GetError());
                    failed = 1;
                    break;
                }
            }
#if PROTEUS_TESTBED_HAS_GFX3D
            if (!showing_splash && SDL_GetRendererOutputSize(renderer, &output_width, &output_height) == 0 && output_height > 0) {
                const float elapsed = static_cast<float>(SDL_GetTicks()) / 1000.0f;
                const Matrix4 mvp = sample_cube_transform(elapsed * 0.7f + yaw_offset,
                    elapsed * 0.43f + pitch_offset,
                    static_cast<float>(output_width) / static_cast<float>(output_height));
                const auto result = proteus_gfx_sdl2_draw_triangles_3d(renderer,
                    gltf_texture ? gltf_texture : image_texture,
                    model_vertices.data(), static_cast<uint32_t>(model_vertices.size()),
                    model_indices.data(), static_cast<uint32_t>(model_indices.size()), mvp.data());
                if (result != PROTEUS_GFX_SDL2_OK) {
                    fprintf(stderr, "Sample 3D mesh draw failed (%d): %s\n", static_cast<int>(result), SDL_GetError());
                    failed = 1;
                    break;
                }
            }
#endif
            SDL_RenderPresent(renderer);
        }
        ++frame;
        if (options.frames && frame >= options.frames) running = 0;
        SDL_Delay(16);
    }

    if (options.require_input && !observed_input) {
        fprintf(stderr, "No input event observed\n");
        failed = 1;
    }
    if (joystick) SDL_JoystickClose(joystick);
#if PROTEUS_TESTBED_HAS_UI
    ui_renderer.reset();
    if (options.menu) proteus::stop_audio_stream();
#endif
#if PROTEUS_TESTBED_HAS_SCENE_GLTF
    scene_gltf_renderer.reset();
    if (scene_gfx_device) proteus_gfx_destroy(scene_gfx_device);
#endif

    if (image_texture) SDL_DestroyTexture(image_texture);
    if (gltf_texture && gltf_texture != image_texture) SDL_DestroyTexture(gltf_texture);
    if (font_texture) SDL_DestroyTexture(font_texture);
    if (splash_texture) SDL_DestroyTexture(splash_texture);
    if (hero_atlas_texture) SDL_DestroyTexture(hero_atlas_texture);
#if PROTEUS_TESTBED_HAS_IMAGE
    proteus_image_free(&image);
    proteus_image_free(&gltf_image);
    proteus_image_free(&splash_image);
    proteus_image_free(&hero_atlas_image);
#endif
#if PROTEUS_TESTBED_HAS_TTF
    if (ttf_open) proteus_ttf_close();
    proteus_image_free(&rendered_text);
#endif
    if (wav_buffer) SDL_FreeWAV(wav_buffer);
    if (audio_device) SDL_CloseAudioDevice(audio_device);
#if PROTEUS_TESTBED_HAS_MIXER
    if (mixer_open) proteus_mixer_close();
#endif
#if PROTEUS_TESTBED_HAS_NET
    if (network_open) proteus_net_quit();
#endif
    if (renderer) SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return failed ? 1 : 0;
}
