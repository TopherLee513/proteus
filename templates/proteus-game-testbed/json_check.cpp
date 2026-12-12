#include <json/json.h>
#include <cstdio>
#include <fstream>
#include <string>

int proteus_testbed_json(const char *path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        std::fprintf(stderr, "Cannot open JSON: %s\n", path);
        return 1;
    }
    Json::CharReaderBuilder builder;
    Json::Value json;
    std::string errors;
    if (!Json::parseFromStream(builder, input, &json, &errors) || input.bad()) {
        std::fprintf(stderr, "Invalid or unreadable JSON: %s (%s)\n", path, errors.c_str());
        return 1;
    }
    std::printf("JSON loaded: %s (jsoncpp type %d)\n", path, static_cast<int>(json.type()));
    return 0;
}
