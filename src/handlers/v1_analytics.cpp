#include "v1_analytics.h"
#include <userver/components/component_context.hpp>
#include <userver/formats/json/serialize.hpp>
#include <userver/storages/postgres/component.hpp>
#include <userver/logging/log.hpp>

namespace cake::handlers::v1_analytics {

GetAnalytics::GetAnalytics(const userver::components::ComponentConfig& config,
                           const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context),
      pg_cluster_(context.FindComponent<userver::components::Postgres>("postgres-cake-db").GetCluster()) {}

std::string GetAnalytics::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    const auto& role = request.GetHeader("X-User-Role");
    if (role != "admin") {
        request.SetResponseStatus(userver::server::http::HttpStatus::kForbidden);
        return R"({"error": "Access denied. Admin role required."})";
    }

    try {
        userver::formats::json::ValueBuilder response;

        auto res_revenue = pg_cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kSlave,
            R"(
                SELECT 
                    to_char(created_at, 'YYYY-MM') as month,
                    COUNT(id) as orders_count,
                    COALESCE(SUM(total_price), 0)::float8 as total_revenue
                FROM orders
                WHERE status != 'cancelled'
                GROUP BY 1
                ORDER BY 1 DESC
                LIMIT 12
            )"
        );

        userver::formats::json::ValueBuilder revenue_array;
        revenue_array = userver::formats::json::Type::kArray;

        for (const auto& row : res_revenue) {
            userver::formats::json::ValueBuilder item;
            item["month"] = row["month"].As<std::string>();
            item["orders_count"] = row["orders_count"].As<int64_t>();
            item["total_revenue"] = row["total_revenue"].As<double>();
            revenue_array.PushBack(item.ExtractValue());
        }
        response["monthly_revenue"] = revenue_array;

        auto res_top_cakes = pg_cluster_->Execute(
            userver::storages::postgres::ClusterHostType::kSlave,
            R"(
                SELECT 
                    c.name,
                    SUM(oi.quantity) as total_sold,
                    SUM(oi.price * oi.quantity)::float8 as revenue_generated
                FROM order_items oi
                JOIN cakes c ON oi.cake_id = c.id
                GROUP BY c.name
                ORDER BY total_sold DESC
                LIMIT 5
            )"
        );

        userver::formats::json::ValueBuilder cakes_array;
        cakes_array = userver::formats::json::Type::kArray;

        for (const auto& row : res_top_cakes) {
            userver::formats::json::ValueBuilder item;
            item["name"] = row["name"].As<std::string>();
            item["total_sold"] = row["total_sold"].As<int64_t>();
            item["revenue_generated"] = row["revenue_generated"].As<double>();
            cakes_array.PushBack(item.ExtractValue());
        }
        response["top_cakes"] = cakes_array;

        return userver::formats::json::ToString(response.ExtractValue());

    } catch (const std::exception& ex) {
        LOG_ERROR() << "Analytics error: " << ex.what();
        
        request.SetResponseStatus(userver::server::http::HttpStatus::kInternalServerError);
        userver::formats::json::ValueBuilder err;
        err["error"] = ex.what();
        return userver::formats::json::ToString(err.ExtractValue());
    }
}

} // namespace cake::handlers::v1_analytics