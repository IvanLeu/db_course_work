#include "v1_orders.h"
#include <userver/components/component_context.hpp>
#include <userver/formats/json/serialize.hpp>
#include <userver/storages/postgres/component.hpp>
#include <userver/utils/datetime.hpp>
#include <userver/logging/log.hpp>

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
    int64_t user_id = std::stoll(user_id_str);

    auto body = userver::formats::json::FromString(request.RequestBody());
    
    if (!body.HasMember("items") || body["items"].IsEmpty()) {
        request.SetResponseStatus(userver::server::http::HttpStatus::kBadRequest);
        return R"({"error": "Items required"})";
    }
    std::string address = body["address"].As<std::string>("");

    LOG_INFO() << "Starting transaction for user_id=" << user_id;

    userver::storages::postgres::Transaction trx = pg_cluster_->Begin(
        userver::storages::postgres::ClusterHostType::kMaster,
        userver::storages::postgres::TransactionOptions{}
    );

    try {
        auto res_order = trx.Execute(
            "INSERT INTO orders (user_id, status) VALUES ($1, 'created') RETURNING id",
            user_id
        );
        int64_t order_id = res_order[0][0].As<int64_t>();
        
        LOG_INFO() << "Order created, id=" << order_id;

        for (const auto& item : body["items"]) {
            int64_t cake_id = item["cake_id"].As<int64_t>();
            int quantity = item["quantity"].As<int>();

            auto res_price = trx.Execute("SELECT price::float8 FROM cakes WHERE id = $1", cake_id);
            if (res_price.IsEmpty()) {
                throw std::runtime_error("Cake not found ID: " + std::to_string(cake_id));
            }
            double current_price = res_price[0][0].As<double>();

            trx.Execute(
                "INSERT INTO order_items (order_id, cake_id, quantity, price) VALUES ($1, $2, $3, $4)",
                order_id, cake_id, quantity, current_price
            );
        }

        if (!address.empty()) {
            trx.Execute(
                "INSERT INTO deliveries (order_id, address) VALUES ($1, $2)",
                order_id, address
            );
        }

        LOG_INFO() << "Committing transaction...";
        trx.Commit();
        LOG_INFO() << "Transaction committed successfully";

        userver::formats::json::ValueBuilder response;
        response["order_id"] = order_id;
        response["status"] = "created";
        return userver::formats::json::ToString(response.ExtractValue());

    } catch (const std::exception& ex) {
        
        LOG_ERROR() << "Transaction failed: " << ex.what();
        
        request.SetResponseStatus(userver::server::http::HttpStatus::kInternalServerError);
        userver::formats::json::ValueBuilder err;
        err["error"] = ex.what();
        return userver::formats::json::ToString(err.ExtractValue());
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
    int64_t user_id = std::stoll(user_id_str);

    auto result = pg_cluster_->Execute(
        userver::storages::postgres::ClusterHostType::kSlave,
        R"(
            SELECT 
                o.id, o.status, o.total_price::float8, o.created_at,
                d.address, d.tracking_code::TEXT
            FROM orders o
            LEFT JOIN deliveries d ON o.id = d.order_id
            WHERE o.user_id = $1
            ORDER BY o.created_at DESC
        )",
        user_id
    );

    userver::formats::json::ValueBuilder orders_array;
    orders_array = userver::formats::json::Type::kArray;

    for (const auto& row : result) {
        userver::formats::json::ValueBuilder item;
        item["id"] = row["id"].As<int64_t>();
        item["status"] = row["status"].As<std::string>();
        item["total_price"] = row["total_price"].As<double>();
        
        auto time_point = row["created_at"].As<std::chrono::system_clock::time_point>();
        item["created_at"] = userver::utils::datetime::Timestring(time_point);

        if (!row["address"].IsNull()) {
            userver::formats::json::ValueBuilder del;
            del["address"] = row["address"].As<std::string>();
            del["tracking_code"] = row["tracking_code"].As<std::string>();
            item["delivery"] = del;
        }
        
        orders_array.PushBack(item.ExtractValue());
    }

    userver::formats::json::ValueBuilder response;
    response["items"] = orders_array;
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
    int64_t user_id = std::stoll(user_id_str);
    int64_t order_id = std::stoll(request.GetPathArg("id"));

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
        return R"({"error": "Order not found or cannot be cancelled"})";
    }

    userver::formats::json::ValueBuilder response;
    response["status"] = "cancelled";
    response["order_id"] = order_id;
    return userver::formats::json::ToString(response.ExtractValue());
}

} // namespace cake::handlers::v1_orders