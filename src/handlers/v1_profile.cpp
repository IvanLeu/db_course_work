#include "v1_profile.h"
#include "models/user.h"
#include <userver/components/component_context.hpp>
#include <userver/formats/json/serialize.hpp>
#include <userver/storages/postgres/component.hpp>
#include <userver/utils/datetime.hpp>

namespace cake::handlers::v1_profile 
{

GetProfile::GetProfile(const userver::components::ComponentConfig& config,
                       const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context),
      pg_cluster_(context.FindComponent<userver::components::Postgres>("postgres-cake-db").GetCluster()) {}

std::string GetProfile::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    const auto& user_id_str = request.GetHeader("X-User-Id");
    if (user_id_str.empty()) {
        request.SetResponseStatus(userver::server::http::HttpStatus::kUnauthorized);
        return "{}";
    }
    long user_id = std::stol(user_id_str);

    auto result = pg_cluster_->Execute(
        userver::storages::postgres::ClusterHostType::kSlave,
        "SELECT id, full_name, email, phone, role, created_at FROM users WHERE id = $1",
        user_id
    );

    if (result.IsEmpty()) {
        request.SetResponseStatus(userver::server::http::HttpStatus::kNotFound);
        return "{}";
    }

    const auto& row = result[0];
    cake::models::User user;
    user.id = row["id"].As<long>();
    user.full_name = row["full_name"].As<std::string>();
    user.email = row["email"].As<std::string>();
    user.role = row["role"].As<std::string>();
    
    if (!row["phone"].IsNull()) {
        user.phone = row["phone"].As<std::string>();
    }

    auto time_point = row["created_at"].As<std::chrono::system_clock::time_point>();
    user.created_at = userver::utils::datetime::Timestring(time_point);

    return userver::formats::json::ToString(
        userver::formats::json::ValueBuilder(user).ExtractValue()
    );
}

} // namespace cake::handlers::v1_profile