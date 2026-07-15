#pragma once
#include <string>
#include <nlohmann/json.hpp>

struct Item {
    int id = 0;
    std::string name;
    std::string value;
};

inline void to_json(nlohmann::json& j, const Item& item) {
    j = nlohmann::json{
        {"id", item.id},
        {"name", item.name},
        {"value", item.value}
    };
}

inline void from_json(const nlohmann::json& j, Item& item) {
    j.at("id").get_to(item.id);
    j.at("name").get_to(item.name);
    j.at("value").get_to(item.value);
}
