#pragma once

#include <userver/server/handlers/http_handler_base.hpp>
#include <userver/storages/postgres/cluster.hpp>

namespace cake::handlers::v1_catalog 
{

class GetCakes : public userver::server::handlers::HttpHandlerBase {
public:
    static constexpr std::string_view kName = "handler-catalog-list";

    GetCakes(const userver::components::ComponentConfig& config,
             const userver::components::ComponentContext& context);

    std::string HandleRequestThrow(
        const userver::server::http::HttpRequest& request,
        userver::server::request::RequestContext&) const override;

private:
    userver::storages::postgres::ClusterPtr pg_cluster_;
};

class AddCake : public userver::server::handlers::HttpHandlerBase {
public:
    static constexpr std::string_view kName = "handler-catalog-add";

    AddCake(const userver::components::ComponentConfig& config,
            const userver::components::ComponentContext& context);

    std::string HandleRequestThrow(
        const userver::server::http::HttpRequest& request,
        userver::server::request::RequestContext&) const override;

private:
    userver::storages::postgres::ClusterPtr pg_cluster_;
};

} // namespace cake::handlers::v1_catalog