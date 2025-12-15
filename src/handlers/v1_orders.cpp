#include "v1_orders.h"
#include "models/order.h"
#include <userver/components/component_context.hpp>
#include <userver/formats/json/serialize.hpp>
#include <userver/storages/postgres/component.hpp>
#include <userver/utils/datetime.hpp>

namespace cake::handlers::v1_orders 
{

MakeOrder::MakeOrder(const userver::components::ComponentConfig& config,
                     const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context),
      pg_cluster_(context.FindComponent<userver::components::Postgres>("postgres-cake-db").GetCluster()) {}

std::string MakeOrder::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    const auto& user_id_str = request.GetHeader("X-User-Id");
    if (user_id_str.empty()) {
        request.SetResponseStatus(userver::server::http::HttpStatus::kUnauthorized);
        return "{}";
    }
    long user_id = std::stol(user_id_str);

    auto body = userver::formats::json::FromString(request.RequestBody());
    auto order_req = body.As<cake::models::CreateOrderRequest>();

    auto trx = pg_cluster_->Begin(userver::storages::postgres::Transaction::Rw);

    try {
        auto res_order = trx.Execute(
            "INSERT INTO orders (user_id, status) VALUES ($1, 'created') RETURNING id",
            user_id
        );
        long order_id = res_order[0][0].As<long>();

        for (const auto& item : order_req.items) {
            auto res_price = trx.Execute("SELECT price FROM cakes WHERE id = $1", item.cake_id);
            if (res_price.IsEmpty()) {
                throw std::runtime_error("Cake not found ID: " + std::to_string(item.cake_id));
            }
            double current_price = res_price[0][0].As<double>();

            trx.Execute(
                "INSERT INTO order_items (order_id, cake_id, quantity, price) VALUES ($1, $2, $3, $4)",
                order_id, item.cake_id, item.quantity, current_price
            );
        }

        if (!order_req.address.empty()) {
            trx.Execute(
                "INSERT INTO deliveries (order_id, address) VALUES ($1, $2)",
                order_id, order_req.address
            );
        }

        trx.Commit();

        userver::formats::json::ValueBuilder response;
        response["order_id"] = order_id;
        response["status"] = "created";
        return userver::formats::json::ToString(response.ExtractValue());

    } catch (const std::exception& ex) {
        trx.Rollback();
        request.SetResponseStatus(userver::server::http::HttpStatus::kBadRequest);
        return userver::formats::json::ToString(
            userver::formats::json::MakeObject("error", ex.what())
        );
    }
}

GetOrders::GetOrders(const userver::components::ComponentConfig& config,
                     const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context),
      pg_cluster_(context.FindComponent<userver::components::Postgres>("postgres-cake-db").GetCluster()) {}

std::string GetOrders::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    const auto& user_id_str = request.GetHeader("X-User-Id");
    if (user_id_str.empty()) {
        request.SetResponseStatus(userver::server::http::HttpStatus::kUnauthorized);
        return "{}";
    }
    long user_id = std::stol(user_id_str);

    const auto query = R"(
        SELECT 
            o.id, 
            o.status, 
            o.total_price, 
            o.created_at,
            d.address,
            d.tracking_code
        FROM orders o
        LEFT JOIN deliveries d ON o.id = d.order_id
        WHERE o.user_id = $1
        ORDER BY o.created_at DESC
    )";

    auto result = pg_cluster_->Execute(userver::storages::postgres::ClusterHostType::kSlave, query, user_id);

    std::vector<cake::models::Order> orders;
    orders.reserve(result.Size());

    for (const auto& row : result) {
        cake::models::Order order;
        order.id = row["id"].As<long>();
        order.status = row["status"].As<std::string>();
        order.total_price = row["total_price"].As<double>();
        
        auto time_point = row["created_at"].As<std::chrono::system_clock::time_point>();
        order.created_at = userver::utils::datetime::Timestring(time_point);

        if (!row["address"].IsNull()) {
            cake::models::DeliveryInfo del;
            del.address = row["address"].As<std::string>();
            del.tracking_code = row["tracking_code"].As<std::string>();
            order.delivery = del;
        }

        // Примечание: items (список тортов) в списке заказов мы пока оставляем пустым,
        // чтобы не усложнять запрос. Обычно для деталей делают отдельный запрос GET /orders/{id}
        
        orders.push_back(order);
    }

    userver::formats::json::ValueBuilder response;
    response["items"] = orders;
    return userver::formats::json::ToString(response.ExtractValue());
}

CancelOrder::CancelOrder(const userver::components::ComponentConfig& config,
                         const userver::components::ComponentContext& context)
    : HttpHandlerBase(config, context),
      pg_cluster_(context.FindComponent<userver::components::Postgres>("postgres-cake-db").GetCluster()) {}

std::string CancelOrder::HandleRequestThrow(
    const userver::server::http::HttpRequest& request,
    userver::server::request::RequestContext&) const {

    const auto& user_id_str = request.GetHeader("X-User-Id");
    if (user_id_str.empty()) {
        request.SetResponseStatus(userver::server::http::HttpStatus::kUnauthorized);
        return "{}";
    }
    long user_id = std::stol(user_id_str);

    const auto& order_id_str = request.GetPathArg("id");
    long order_id = std::stol(order_id_str);

    auto result = pg_cluster_->Execute(
        userver::storages::postgres::ClusterHostType::kMaster,
        R"(
            UPDATE orders 
            SET status = 'cancelled' 
            WHERE id = $1 AND user_id = $2 AND status NOT IN ('delivered', 'cancelled')
            RETURNING id
        )",
        order_id, user_id
    );

    if (result.IsEmpty()) {
        request.SetResponseStatus(userver::server::http::HttpStatus::kConflict);
        return userver::formats::json::ToString(
            userver::formats::json::MakeObject("error", "Order not found, already cancelled or delivered")
        );
    }

    return userver::formats::json::ToString(
        userver::formats::json::MakeObject("status", "cancelled", "order_id", order_id)
    );
}

} // namespace cake::handlers::v1_orders