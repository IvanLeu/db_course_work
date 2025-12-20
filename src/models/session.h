#pragma once

#include <string>
#include <userver/formats/json/value.hpp>
#include <userver/formats/json/value_builder.hpp>

namespace cake::models 
{

struct Session {
    std::string token;     
    std::string expires_at;

    userver::formats::json::Value ToJson() const {
        userver::formats::json::ValueBuilder builder;
        builder["token"] = token;
        builder["expires_at"] = expires_at;
        return builder.ExtractValue();
    }
};

} // namespace cake::models