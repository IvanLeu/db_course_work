#include "v1_profile.h"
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
    int64_t user_id = std::stoll(user_id_str);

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
    
    userver::formats::json::ValueBuilder response;
    response["id"] = row["id"].As<int64_t>();
    response["full_name"] = row["full_name"].As<std::string>();
    response["email"] = row["email"].As<std::string>();
    response["role"] = row["role"].As<std::string>();
    
    if (!row["phone"].IsNull()) {
        response["phone"] = row["phone"].As<std::string>();
    }

    auto time_point = row["created_at"].As<std::chrono::system_clock::time_point>();
    response["created_at"] = userver::utils::datetime::Timestring(time_point);

    return userver::formats::json::ToString(response.ExtractValue());
}

} // namespace cake::handlers::v1_profile