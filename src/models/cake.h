#pragma once

#include <string>
#include <userver/formats/json/value.hpp>
#include <userver/formats/serialize/common.hpp>

namespace cake::models 
{

struct Cake {
    long id;
    std::string name;
    std::string description;
    double price;
    bool is_custom;
};

inline userver::formats::json::Value Serialize(const Cake& cake,
                                        userver::formats::serialize::To<userver::formats::json::Value>) {
    userver::formats::json::ValueBuilder builder;
    builder["id"] = cake.id;
    builder["name"] = cake.name;
    builder["description"] = cake.description;
    builder["price"] = cake.price;
    builder["is_custom"] = cake.is_custom;
    return builder.ExtractValue();
}

} // namespace cake::models