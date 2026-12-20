#include <proteus/scene_json.hpp>

#include <string>

int main() {
    std::string error;
    const auto root = proteus::load_scene_json(
        R"({"schema_version":1,"root":{"type":"Node","name":"Root"}})", error);
    return root && error.empty() ? 0 : 1;
}
