#include "v1_auth.hpp"
#include "models/user.hpp"
#include "models/session.hpp"

#include <userver/components/component_context.hpp>
#include <userver/formats/json/serialize.hpp>
#include <userver/storages/postgres/component.hpp>
#include <userver/utils/generators.hpp>

namespace cake::handlers::v1_auth 
{

Register::Register(const userver::components::ComponentConfig& config,
                   const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context),
      pg_cluster_(context.FindComponent<userver::components::Postgres>("postgres-cake-db").GetCluster()) {}

std::string Register::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    auto request_body = userver::formats::json::FromString(request.RequestBody());
    auto user_req = request_body.As<cake::models::UserRegisterRequest>();

    const auto query = R"(
        INSERT INTO users (full_name, email, password_hash, phone, role)
        VALUES ($1, $2, crypt($3, gen_salt('bf')), $4, 'customer')
        RETURNING id
    )";

    std::int32_t id = 0;
    try {
        auto result = pg_cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kMaster,
            query,
            user_req.full_name,
            user_req.email,
            user_req.password,
            user_req.phone
        );
        id = result[0][0].As<std::int32_t>();
    } catch (const userver::storages::postgres::UniqueViolation& ex) {
        request.SetResponseStatus(userver::server::http::HttpStatus::kConflict);
        return userver::formats::json::ToString(
            userver::formats::json::MakeObject("error", "Email or phone already exists")
        );
    }

    userver::formats::json::ValueBuilder response;
    response["id"] = id;
    response["status"] = "created";
    return userver::formats::json::ToString(response.ExtractValue());
}


Login::Login(const userver::components::ComponentConfig& config,
             const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context),
      pg_cluster_(context.FindComponent<userver::components::Postgres>("postgres-cake-db").GetCluster()) {}

std::string Login::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    auto request_body = userver::formats::json::FromString(request.RequestBody());
    auto login_req = request_body.As<cake::models::UserLoginRequest>();

    auto user_res = pg_cluster_->Execute(
        userver::storages::postgres::ClusterHostType::kSlave,
        R"(
            SELECT id, role 
            FROM users 
            WHERE email = $1 
              AND password_hash = crypt($2, password_hash)
        )",
        login_req.email,
        login_req.password
    );

    if (user_res.IsEmpty()) {
        request.SetResponseStatus(userver::server::http::HttpStatus::kUnauthorized);
        return userver::formats::json::ToString(
            userver::formats::json::MakeObject("error", "Invalid email or password")
        );
    }

    std::int32_t user_id = user_res[0]["id"].As<std::int32_t>();

    std::string new_token = userver::utils::generators::GenerateUuid();

    auto session_res = pg_cluster_->Execute(
        userver::storages::postgres::ClusterHostType::kMaster,
        R"(
            INSERT INTO sessions (user_id, refresh_token, expires_at)
            VALUES ($1, $2, NOW() + interval '30 days')
            RETURNING expires_at
        )",
        user_id,
        new_token
    );

    cake::models::Session session_dto;
    session_dto.token = new_token;
    session_dto.expires_at = session_res[0]["expires_at"].As<std::string>();

    return userver::formats::json::ToString(
        userver::formats::json::ValueBuilder(session_dto).ExtractValue()
    );
}

} // namespace cake::handlers::v1_auth