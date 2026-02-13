#include <iostream>
#include <string>

#include <nlohmann/json.hpp>
#include <yaml-cpp/yaml.h>

int main() {
    const YAML::Node node = YAML::Load("name: voiceInput");
    nlohmann::json payload = {
        {"app", node["name"].as<std::string>()},
        {"status", "ok"}
    };

    std::cout << payload.dump() << std::endl;
    return 0;
}
