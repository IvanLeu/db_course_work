#pragma once

#include <string>
#include <optional>
#include <userver/formats/json/value.hpp>
#include <userver/formats/json/value_builder.hpp>
#include <userver/storages/postgres/result_set.hpp>
#include <userver/utils/datetime.hpp>

namespace cake::models 
{

struct UserRegisterRequest {
    std::string full_name;
    std::string email;
    std::string phone;
    std::string password;

    static UserRegisterRequest FromJson(const userver::formats::json::Value& json) {
        return UserRegisterRequest{
            json["full_name"].As<std::string>(),
            json["email"].As<std::string>(),
            json["phone"].As<std::string>(""),
            json["password"].As<std::string>()
        };
    }
};

struct UserLoginRequest {
    std::string email;
    std::string password;

    static UserLoginRequest FromJson(const userver::formats::json::Value& json) {
        return UserLoginRequest{
            json["email"].As<std::string>(),
            json["password"].As<std::string>()
        };
    }
};

struct User {
    int64_t id;
    std::string full_name;
    std::string email;
    std::optional<std::string> phone;
    std::string role;
    std::string created_at;

    static User FromRow(const userver::storages::postgres::Row& row) {
        User user;
        user.id = row["id"].As<int64_t>();
        user.full_name = row["full_name"].As<std::string>();
        user.email = row["email"].As<std::string>();
        user.role = row["role"].As<std::string>();
        
        if (!row["phone"].IsNull()) {
            user.phone = row["phone"].As<std::string>();
        }

        auto time_point = row["created_at"].As<std::chrono::system_clock::time_point>();
        user.created_at = userver::utils::datetime::Timestring(time_point);
        
        return user;
    }

    userver::formats::json::Value ToJson() const {
        userver::formats::json::ValueBuilder builder;
        builder["id"] = id;
        builder["full_name"] = full_name;
        builder["email"] = email;
        if (phone.has_value()) builder["phone"] = *phone;
        builder["role"] = role;
        builder["created_at"] = created_at;
        return builder.ExtractValue();
    }
};

} // namespace cake::models