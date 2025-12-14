#pragma once

#include <string>
#include <optional>
#include <userver/formats/json/value.hpp>
#include <userver/formats/parse/common.hpp>
#include <userver/formats/serialize/common.hpp>

namespace cake::models 
{

struct UserRegisterRequest {
    std::string full_name;
    std::string email;
    std::string phone;
    std::string password_hash;
};

struct UserLoginRequest {
    std::string email;
    std::string password_hash;
};

struct User {
    long id;
    std::string full_name;
    std::string email;
    std::string password_hash;
    std::optional<std::string> phone;
    std::string role;
    std::string created_at;
};

inline UserRegisterRequest Parse(const userver::formats::json::Value& json,
                          userver::formats::parse::To<UserRegisterRequest>) {
    return UserRegisterRequest{
        json["full_name"].As<std::string>(),
        json["email"].As<std::string>(),
        json["phone"].As<std::string>(""),
        json["password_hash"].As<std::string>()
    };
}

inline UserLoginRequest Parse(const userver::formats::json::Value& json,
                       userver::formats::parse::To<UserLoginRequest>) {
    return UserLoginRequest{
        json["email"].As<std::string>(),
        json["password_hash"].As<std::string>()
    };
}

inline userver::formats::json::Value Serialize(const User& user,
                                        userver::formats::serialize::To<userver::formats::json::Value>) {
    userver::formats::json::ValueBuilder builder;
    builder["id"] = user.id;
    builder["full_name"] = user.full_name;
    builder["email"] = user.email;
    builder["password_hash"] = user.password_hash;
    if (user.phone) builder["phone"] = *user.phone;
    builder["role"] = user.role;
    builder["created_at"] = user.created_at;
    return builder.ExtractValue();
}

} // namespace cake::models