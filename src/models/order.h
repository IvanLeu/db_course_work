#pragma once

#include <string>
#include <vector>
#include <optional>
#include <userver/formats/json/value.hpp>
#include <userver/formats/json/value_builder.hpp>
#include <userver/storages/postgres/result_set.hpp>
#include <userver/utils/datetime.hpp>

namespace cake::models 
{

struct Order {
    int64_t id;
    std::string status;
    double total_price;
    std::string created_at;
    
    std::optional<std::string> delivery_address;
    std::optional<std::string> tracking_code;

    static Order FromRow(const userver::storages::postgres::Row& row) {
        Order order;
        order.id = row["id"].As<int64_t>();
        order.status = row["status"].As<std::string>();
        order.total_price = row["total_price"].As<double>();
        
        auto time_point = row["created_at"].As<std::chrono::system_clock::time_point>();
        order.created_at = userver::utils::datetime::Timestring(time_point);

        if (!row["address"].IsNull()) {
            order.delivery_address = row["address"].As<std::string>();
        }
        if (!row["tracking_code"].IsNull()) {
            order.tracking_code = row["tracking_code"].As<std::string>();
        }
        
        return order;
    }

    userver::formats::json::Value ToJson() const {
        userver::formats::json::ValueBuilder builder;
        builder["id"] = id;
        builder["status"] = status;
        builder["total_price"] = total_price;
        builder["created_at"] = created_at;
        
        if (delivery_address.has_value()) {
            userver::formats::json::ValueBuilder del;
            del["address"] = *delivery_address;
            if (tracking_code.has_value()) {
                del["tracking_code"] = *tracking_code;
            }
            builder["delivery"] = del;
        }
        
        return builder.ExtractValue();
    }
};

struct CreateOrderItemRequest {
    int64_t cake_id;
    int quantity;
};

struct CreateOrderRequest {
    std::string address;
    std::vector<CreateOrderItemRequest> items;

    static CreateOrderRequest FromJson(const userver::formats::json::Value& json) {
        CreateOrderRequest req;
        req.address = json["address"].As<std::string>("");
        
        if (json.HasMember("items")) {
            for (const auto& item : json["items"]) {
                req.items.push_back(CreateOrderItemRequest{
                    item["cake_id"].As<int64_t>(),
                    item["quantity"].As<int>()
                });
            }
        }
        return req;
    }
};

} // namespace cake::models