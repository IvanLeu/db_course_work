#include "v1_auth.h"
#include "models/user.h"
#include "models/session.h"

#include <userver/components/component_context.hpp>
#include <userver/formats/json/serialize.hpp>
#include <userver/storages/postgres/component.hpp>

namespace cake::handlers::v1_auth 
{

Register::Register(const userver::components::ComponentConfig& config,
                   const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context),
      pg_cluster_(context.FindComponent<userver::components::Postgres>("postgres-cake-db").GetCluster()) {}

std::string Register::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    auto body = userver::formats::json::FromString(request.RequestBody());
    
    auto req = cake::models::UserRegisterRequest::FromJson(body);

    const auto query = R"(
        INSERT INTO users (full_name, email, password_hash, phone, role)
        VALUES ($1, $2, crypt($3, gen_salt('bf')), $4, 'customer')
        RETURNING id
    )";

    try {
        auto result = pg_cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kMaster,
            query,
            req.full_name,
            req.email,
            req.password,
            req.phone
        );
        
        userver::formats::json::ValueBuilder response;
        response["id"] = result[0][0].As<int64_t>();
        response["status"] = "created";
        return userver::formats::json::ToString(response.ExtractValue());

    } catch (const userver::storages::postgres::UniqueViolation&) {
        request.SetResponseStatus(userver::server::http::HttpStatus::kConflict);
        return R"({"error": "Email or phone already exists"})";
    }
}

Login::Login(const userver::components::ComponentConfig& config,
             const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context),
      pg_cluster_(context.FindComponent<userver::components::Postgres>("postgres-cake-db").GetCluster()) {}

std::string Login::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    auto body = userver::formats::json::FromString(request.RequestBody());
    auto req = cake::models::UserLoginRequest::FromJson(body);

    auto user_res = pg_cluster_->Execute(
        userver::storages::postgres::ClusterHostType::kSlave,
        R"(
            SELECT id, role 
            FROM users 
            WHERE email = $1 
              AND password_hash = crypt($2, password_hash)
        )",
        req.email,
        req.password
    );

    if (user_res.IsEmpty()) {
        request.SetResponseStatus(userver::server::http::HttpStatus::kUnauthorized);
        return R"({"error": "Invalid email or password"})";
    }

    int64_t user_id = user_res[0]["id"].As<int64_t>();
    std::string user_role = user_res[0]["role"].As<std::string>();

    std::string user_agent = request.GetHeader("User-Agent");
    std::string ip_address = request.GetRemoteAddress().PrimaryAddressString();

    auto session_res = pg_cluster_->Execute(
        userver::storages::postgres::ClusterHostType::kMaster,
        R"(
            INSERT INTO sessions (user_id, refresh_token, user_agent, ip_address, expires_at)
            VALUES ($1, gen_random_uuid()::text, $2, $3::inet, NOW() + interval '30 days')
            RETURNING refresh_token, expires_at::TEXT
        )",
        user_id,
        user_agent,
        ip_address
    );

    cake::models::Session session;
    session.token = session_res[0]["refresh_token"].As<std::string>();
    session.expires_at = session_res[0]["expires_at"].As<std::string>();

    userver::formats::json::ValueBuilder response = userver::formats::json::ValueBuilder(session.ToJson());
    response["user_id"] = user_id;
    response["role"] = user_role;

    return userver::formats::json::ToString(response.ExtractValue());
}

} // namespace cake::handlers::v1_auth