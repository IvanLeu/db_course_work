#include <userver/clients/dns/component.hpp>
#include <userver/clients/http/component.hpp>
#include <userver/components/component_list.hpp>
#include <userver/components/minimal_server_component_list.hpp>
#include <userver/server/handlers/ping.hpp>
#include <userver/server/handlers/tests_control.hpp>
#include <userver/storages/postgres/component.hpp>
#include <userver/testsuite/testsuite_support.hpp>
#include <userver/utils/daemon_run.hpp>

#include "handlers/append_auth.h"
#include "handlers/append_catalog.h"
#include "handlers/append_orders.h"
#include "handlers/append_profile.h"
#include "handlers/append_warehouse.h"
#include "handlers/append_analytics.h"

int main(int argc, char* argv[]) {
    auto component_list = userver::components::MinimalServerComponentList()
                            .Append<userver::server::handlers::Ping>()
                            .Append<userver::components::TestsuiteSupport>()
                            .Append<userver::components::HttpClient>()
                            .Append<userver::server::handlers::TestsControl>()
                            .Append<userver::clients::dns::Component>()
                            .Append<userver::components::Postgres>("postgres-cake-db");

    cake::handlers::AppendAuth(component_list);
    cake::handlers::AppendCatalog(component_list);
    cake::handlers::AppendOrders(component_list);
    cake::handlers::AppendProfile(component_list);
    cake::handlers::AppendWarehouse(component_list);
    cake::handlers::AppendAnalytics(component_list);

    return userver::utils::DaemonMain(argc, argv, component_list);
}