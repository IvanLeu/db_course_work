#include "v1_warehouse.h"
#include <userver/components/component_context.hpp>
#include <userver/formats/json/serialize.hpp>
#include <userver/storages/postgres/component.hpp>

namespace cake::handlers::v1_warehouse 
{

struct IngredientImportItem {
    std::string name;
    std::string unit;
    double cost;
    int quantity;
};

IngredientImportItem Parse(const userver::formats::json::Value& json,
                           userver::formats::parse::To<IngredientImportItem>) {
    return IngredientImportItem{
        json["name"].As<std::string>(),
        json["unit"].As<std::string>(),
        json["cost"].As<double>(),
        json["quantity"].As<int>()
    };
}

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
        return userver::formats::json::ToString(
            userver::formats::json::MakeObject("error", "Input must be an array")
        );
    }
    
    auto items = body.As<std::vector<IngredientImportItem>>();

    int success_count = 0;
    userver::formats::json::ValueBuilder errors_builder;
    errors_builder.SetType(userver::formats::json::Type::kArray);

    for (const auto& item : items) {
        try 
        {
            if (item.cost <= 0 || item.quantity < 0) {
                throw std::runtime_error("Invalid cost or quantity");
            }

            pg_cluster_->Execute(
                userver::storages::postgres::ClusterHostType::kMaster,
                R"(
                    INSERT INTO ingredients (name, unit, cost_per_unit, stock_qty)
                    VALUES ($1, $2, $3, $4)
                    ON CONFLICT (name) DO UPDATE
                    SET 
                        cost_per_unit = EXCLUDED.cost_per_unit, -- Обновляем цену на новую
                        stock_qty = ingredients.stock_qty + EXCLUDED.stock_qty, -- ПЛЮСУЕМ количество
                        updated_at = now()
                )",
                item.name,
                item.unit,
                item.cost,
                item.quantity
            );

            success_count++;

        } catch (const std::exception& ex) {
            LOG_WARNING() << "Failed to import item '" << item.name << "': " << ex.what();
            
            userver::formats::json::ValueBuilder err_obj;
            err_obj["item_name"] = item.name;
            err_obj["error"] = ex.what();
            errors_builder.PushBack(err_obj.ExtractValue());
        }
    }

    userver::formats::json::ValueBuilder response;
    response["processed_total"] = items.size();
    response["success_count"] = success_count;
    response["errors"] = errors_builder.ExtractValue();

    return userver::formats::json::ToString(response.ExtractValue());
}

} // namespace cake::handlers::v1_warehouse