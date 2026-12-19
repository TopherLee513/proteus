#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>

namespace {
bool contains(const std::string &source, const char *needle) {
    return source.find(needle) != std::string::npos;
}

bool load(const std::string &directory, const char *name, std::string &source) {
    std::ifstream file(directory + "/" + name);
    if (!file) return false;
    source.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return true;
}

bool has_attribute(const std::string &source, unsigned location, const char *type,
                   const char *name) {
    const std::string declaration = "layout(location = " + std::to_string(location) +
        ") in " + type + " " + name + ";";
    return contains(source, declaration.c_str());
}

bool has_varying(const std::string &source, const char *direction, unsigned location,
                 const char *type, const char *name) {
    const std::string declaration = "layout(location = " + std::to_string(location) +
        ") " + direction + " " + type + " " + name + ";";
    return contains(source, declaration.c_str());
}
}

int main(int argc, char **argv) {
    if (argc != 2) return EXIT_FAILURE;
    const std::string directory = argv[1];
    std::string basic_vertex, basic_fragment, textured_vertex, textured_fragment;
    std::string mvp_vertex, mvp_textured_vertex;
    if (!load(directory, "basic.vert", basic_vertex) ||
        !load(directory, "basic.frag", basic_fragment) ||
        !load(directory, "textured.vert", textured_vertex) ||
        !load(directory, "textured.frag", textured_fragment) ||
        !load(directory, "mvp.vert", mvp_vertex) ||
        !load(directory, "mvp_textured.vert", mvp_textured_vertex))
        return EXIT_FAILURE;

    const auto position = [](const std::string &s) {
        return has_attribute(s, 0, "vec3", "aPosition");
    };
    const auto color = [](const std::string &s) {
        return has_attribute(s, 1, "vec4", "aColor");
    };
    const auto uv = [](const std::string &s) {
        return has_attribute(s, 2, "vec2", "aUv");
    };
    const auto color_output = [](const std::string &s) {
        return has_varying(s, "out", 0, "vec4", "vColor");
    };
    const auto color_input = [](const std::string &s) {
        return has_varying(s, "in", 0, "vec4", "vColor");
    };
    const auto uv_output = [](const std::string &s) {
        return has_varying(s, "out", 1, "vec2", "vUv");
    };
    const auto uv_input = [](const std::string &s) {
        return has_varying(s, "in", 1, "vec2", "vUv");
    };
    const auto mvp_block = [](const std::string &s) {
        return contains(s, "uniform ProteusTransforms") && contains(s, "mat4 uMvp;") &&
               contains(s, "uMvp * vec4(aPosition, 1.0)");
    };

    if (!position(basic_vertex) || !color(basic_vertex) ||
        !color_output(basic_vertex) || !color_input(basic_fragment) ||
        !position(textured_vertex) || !color(textured_vertex) || !uv(textured_vertex) ||
        !color_output(textured_vertex) || !uv_output(textured_vertex) ||
        !color_input(textured_fragment) || !uv_input(textured_fragment) ||
        !contains(textured_fragment, "uniform sampler2D uTexture;") ||
        !contains(textured_fragment, "texture(uTexture, vUv) * vColor") ||
        !position(mvp_vertex) || !color(mvp_vertex) || !color_output(mvp_vertex) ||
        !mvp_block(mvp_vertex) || !position(mvp_textured_vertex) ||
        !color(mvp_textured_vertex) || !uv(mvp_textured_vertex) ||
        !color_output(mvp_textured_vertex) || !uv_output(mvp_textured_vertex) ||
        !mvp_block(mvp_textured_vertex))
        return EXIT_FAILURE;

    return EXIT_SUCCESS;
}
