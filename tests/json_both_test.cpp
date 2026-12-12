#include <json/json.h>
#include <nlohmann/json.hpp>
#include <sstream>
#include <string>
int main() {
    const char* text = "{\"library\":\"proteus\",\"ok\":true}";
    Json::Value parsed;
    Json::CharReaderBuilder reader;
    std::istringstream input(text);
    std::string errors;
    if (!Json::parseFromStream(reader, input, &parsed, &errors) || !parsed["ok"].asBool()) return 1;
    if (parsed["library"].asString() != "proteus") return 1;
    auto document = nlohmann::json::parse(text);
    if (!document.at("ok").get<bool>() || document.at("library").get<std::string>() != "proteus") return 1;
    if (std::string(PROTEUS_JSONCPP_VERSION) != "1.9.6") return 1;
    if (std::string(PROTEUS_NLOHMANN_JSON_VERSION) != "v3.11.3") return 1;
    return 0;
}
