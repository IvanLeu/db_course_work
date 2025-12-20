#pragma once

#include <string>
#include <userver/formats/json/value.hpp>
#include <userver/formats/json/value_builder.hpp>
#include <userver/storages/postgres/result_set.hpp>

namespace cake::models 
{

struct Cake {
    int64_t id;
    std::string name;
    std::string description;
    double price;
    bool is_custom;

    static Cake FromRow(const userver::storages::postgres::Row& row) {
        return Cake{
            row["id"].As<int64_t>(),
            row["name"].As<std::string>(),
            row["description"].As<std::string>(),
            row["price"].As<double>(),
            row["is_custom"].As<bool>()
        };
    }

    userver::formats::json::Value ToJson() const {
        userver::formats::json::ValueBuilder builder;
        builder["id"] = id;
        builder["name"] = name;
        builder["description"] = description;
        builder["price"] = price;
        builder["is_custom"] = is_custom;
        return builder.ExtractValue();
    }
};

} // namespace cake::models