#pragma once

#include <vector>
#include <string>
#include <optional>
#include <userver/formats/json/value.hpp>
#include <userver/formats/parse/common.hpp>
#include <userver/formats/serialize/common.hpp>

namespace cake::models 
{

struct OrderItem {
    std::string cake_name;
    int quantity;
    double price;
};

struct DeliveryInfo {
    std::string address;
    std::optional<std::string> courier_name;
    std::string tracking_code;
    std::optional<std::string> delivered_at;
};

struct Order {
    long id;
    std::string status;
    double total_price;
    std::string created_at;
    
    std::vector<OrderItem> items;
    std::optional<DeliveryInfo> delivery;
};

struct CreateOrderItemRequest {
    long cake_id;
    int quantity;
};

struct CreateOrderRequest {
    std::vector<CreateOrderItemRequest> items;
    std::string address;
};

inline CreateOrderItemRequest Parse(const userver::formats::json::Value& json,
                             userver::formats::parse::To<CreateOrderItemRequest>) {
    return CreateOrderItemRequest{
        json["cake_id"].As<long>(),
        json["quantity"].As<int>()
    };
}

inline CreateOrderRequest Parse(const userver::formats::json::Value& json,
                         userver::formats::parse::To<CreateOrderRequest>) {
    return CreateOrderRequest{
        json["items"].As<std::vector<CreateOrderItemRequest>>(),
        json["address"].As<std::string>()
    };
}

inline userver::formats::json::Value Serialize(const OrderItem& item,
                                        userver::formats::serialize::To<userver::formats::json::Value>) {
    userver::formats::json::ValueBuilder builder;
    builder["cake_name"] = item.cake_name;
    builder["quantity"] = item.quantity;
    builder["price"] = item.price;
    return builder.ExtractValue();
}

inline userver::formats::json::Value Serialize(const DeliveryInfo& del,
                                        userver::formats::serialize::To<userver::formats::json::Value>) {
    userver::formats::json::ValueBuilder builder;
    builder["address"] = del.address;
    builder["tracking_code"] = del.tracking_code;
    if (del.courier_name) builder["courier_name"] = *del.courier_name;
    if (del.delivered_at) builder["delivered_at"] = *del.delivered_at;
    return builder.ExtractValue();
}

inline userver::formats::json::Value Serialize(const Order& order,
                                        userver::formats::serialize::To<userver::formats::json::Value>) {
    userver::formats::json::ValueBuilder builder;
    builder["id"] = order.id;
    builder["status"] = order.status;
    builder["total_price"] = order.total_price;
    builder["created_at"] = order.created_at;
    builder["items"] = order.items;
    
    if (order.delivery) {
        builder["delivery"] = *order.delivery;
    }
    
    return builder.ExtractValue();
}

} // namespace cake::models