#pragma once

#include <userver/server/handlers/http_handler_base.hpp>
#include <userver/storages/postgres/cluster.hpp>

namespace cake::handlers::v1_orders 
{

class MakeOrder : public userver::server::handlers::HttpHandlerBase {
public:
    static constexpr std::string_view kName = "handler-orders-create";

    MakeOrder(const userver::components::ComponentConfig& config,
              const userver::components::ComponentContext& context);

    std::string HandleRequestThrow(
        const userver::server::http::HttpRequest& request,
        userver::server::request::RequestContext&) const override;

private:
    userver::storages::postgres::ClusterPtr pg_cluster_;
};

class GetOrders : public userver::server::handlers::HttpHandlerBase {
public:
    static constexpr std::string_view kName = "handler-orders-list";

    GetOrders(const userver::components::ComponentConfig& config,
              const userver::components::ComponentContext& context);

    std::string HandleRequestThrow(
        const userver::server::http::HttpRequest& request,
        userver::server::request::RequestContext&) const override;

private:
    userver::storages::postgres::ClusterPtr pg_cluster_;
};

class CancelOrder : public userver::server::handlers::HttpHandlerBase {
public:
    static constexpr std::string_view kName = "handler-orders-cancel";

    CancelOrder(const userver::components::ComponentConfig& config,
                const userver::components::ComponentContext& context);

    std::string HandleRequestThrow(
        const userver::server::http::HttpRequest& request,
        userver::server::request::RequestContext&) const override;

private:
    userver::storages::postgres::ClusterPtr pg_cluster_;
};

} // namespace cake::handlers::v1_orders