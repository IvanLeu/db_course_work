#include "v1_catalog.hpp"
#include "models/cake.hpp"
#include <userver/components/component_context.hpp>
#include <userver/formats/json/serialize.hpp>
#include <userver/storages/postgres/component.hpp>

namespace cake::handlers::v1_catalog 
{

GetCakes::GetCakes(const userver::components::ComponentConfig& config,
                   const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context),
      pg_cluster_(context.FindComponent<userver::components::Postgres>("postgres-cake-db").GetCluster()) {}

std::string GetCakes::HandleRequestThrow(
    const userver::server::http::HttpRequest&,
    userver::server::request::RequestContext&) const {
    
    auto result = pg_cluster_->Execute(
        userver::storages::postgres::ClusterHostType::kSlave,
        "SELECT id, name, description, price, is_custom FROM cakes ORDER BY price ASC"
    );

    std::vector<cake::models::Cake> cakes;
    cakes.reserve(result.Size());

    for (const auto& row : result) {
        cakes.push_back(cake::models::Cake{
            row["id"].As<long>(),
            row["name"].As<std::string>(),
            row["description"].As<std::string>(),
            row["price"].As<double>(),
            row["is_custom"].As<bool>()
        });
    }

    userver::formats::json::ValueBuilder response;
    response["items"] = cakes;
    return userver::formats::json::ToString(response.ExtractValue());
}

AddCake::AddCake(const userver::components::ComponentConfig& config,
                 const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context),
      pg_cluster_(context.FindComponent<userver::components::Postgres>("postgres-cake-db").GetCluster()) {}

std::string AddCake::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    auto body = userver::formats::json::FromString(request.RequestBody());
    
    std::string name = body["name"].As<std::string>();
    std::string desc = body["description"].As<std::string>("");
    double price = body["price"].As<double>();
    bool is_custom = body["is_custom"].As<bool>(false);

    auto result = pg_cluster_->Execute(
        userver::storages::postgres::ClusterHostType::kMaster,
        R"(
            INSERT INTO cakes (name, description, price, is_custom)
            VALUES ($1, $2, $3, $4)
            RETURNING id
        )",
        name, desc, price, is_custom
    );

    userver::formats::json::ValueBuilder response;
    response["id"] = result[0][0].As<long>();
    response["status"] = "created";
    
    return userver::formats::json::ToString(response.ExtractValue());
}

} // namespace cake::handlers::v1_catalog