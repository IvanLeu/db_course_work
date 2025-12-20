#include "v1_catalog.h"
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
        "SELECT id, name, description, price::float8, is_custom FROM cakes ORDER BY price ASC"
    );

    userver::formats::json::ValueBuilder items_array;
    items_array = userver::formats::json::Type::kArray;

    for (const auto& row : result) {
        userver::formats::json::ValueBuilder item;
        item["id"] = row["id"].As<int64_t>();
        item["name"] = row["name"].As<std::string>();
        item["description"] = row["description"].As<std::string>();
        item["price"] = row["price"].As<double>();
        item["is_custom"] = row["is_custom"].As<bool>();
        
        items_array.PushBack(item.ExtractValue());
    }

    userver::formats::json::ValueBuilder response;
    response["items"] = items_array;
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
    
    auto result = pg_cluster_->Execute(
        userver::storages::postgres::ClusterHostType::kMaster,
        R"(
            INSERT INTO cakes (name, description, price, is_custom)
            VALUES ($1, $2, $3, $4)
            RETURNING id
        )",
        body["name"].As<std::string>(),
        body["description"].As<std::string>(""),
        body["price"].As<double>(),
        body["is_custom"].As<bool>(false)
    );

    userver::formats::json::ValueBuilder response;
    response["id"] = result[0][0].As<int64_t>();
    response["status"] = "created";
    
    return userver::formats::json::ToString(response.ExtractValue());
}

} // namespace cake::handlers::v1_catalog