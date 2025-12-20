#include "v1_warehouse.h"
#include <userver/components/component_context.hpp>
#include <userver/formats/json/serialize.hpp>
#include <userver/storages/postgres/component.hpp>
#include <userver/logging/log.hpp>

namespace cake::handlers::v1_warehouse 
{

BatchImportIngredients::BatchImportIngredients(const userver::components::ComponentConfig& config,
                                               const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context),
      pg_cluster_(context.FindComponent<userver::components::Postgres>("postgres-cake-db").GetCluster()) {}

std::string BatchImportIngredients::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    auto body = userver::formats::json::FromString(request.RequestBody());
    
    if (!body.IsArray()) {
        request.SetResponseStatus(userver::server::http::HttpStatus::kBadRequest);
        return R"({"error": "Input must be an array"})";
    }

    int success_count = 0;
    userver::formats::json::ValueBuilder errors_builder;
    errors_builder = userver::formats::json::Type::kArray;

    for (const auto& item : body) {
        std::string name = item["name"].As<std::string>("unknown");

        try {
            std::string unit = item["unit"].As<std::string>();
            double cost = item["cost"].As<double>();
            int quantity = item["quantity"].As<int>();

            if (cost <= 0 || quantity < 0) {
                throw std::runtime_error("Invalid cost or quantity");
            }

            pg_cluster_->Execute(
                userver::storages::postgres::ClusterHostType::kMaster,
                R"(
                    INSERT INTO ingredients (name, unit, cost_per_unit, stock_qty)
                    VALUES ($1, $2, $3, $4)
                    ON CONFLICT (name) DO UPDATE
                    SET 
                        cost_per_unit = EXCLUDED.cost_per_unit,
                        stock_qty = ingredients.stock_qty + EXCLUDED.stock_qty,
                        updated_at = now()
                )",
                name, unit, cost, quantity
            );

            success_count++;

        } catch (const std::exception& ex) {
            LOG_WARNING() << "Failed to import item '" << name << "': " << ex.what();

            userver::formats::json::ValueBuilder err_obj;
            err_obj["item_name"] = name;
            err_obj["error"] = ex.what();
            errors_builder.PushBack(err_obj.ExtractValue());
        }
    }

    userver::formats::json::ValueBuilder response;
    response["processed_total"] = body.GetSize();
    response["success_count"] = success_count;
    response["errors"] = errors_builder;

    return userver::formats::json::ToString(response.ExtractValue());
}

} // namespace cake::handlers::v1_warehouse