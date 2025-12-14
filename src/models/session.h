#pragma once

#include <string>
#include <userver/formats/json/value.hpp>
#include <userver/formats/serialize/common.hpp>

namespace cake::models 
{

struct Session {
    std::string token;     
    std::string expires_at;
};

inline userver::formats::json::Value Serialize(const Session& session,
                                        userver::formats::serialize::To<userver::formats::json::Value>) {
    userver::formats::json::ValueBuilder builder;
    builder["token"] = session.token;
    builder["expires_at"] = session.expires_at;
    return builder.ExtractValue();
}

} // namespace cake::models