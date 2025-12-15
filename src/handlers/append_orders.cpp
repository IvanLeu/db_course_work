#include "append_orders.h"
#include "v1_orders.h"

namespace cake::handlers 
{
    void AppendOrders(userver::components::ComponentList& component_list) {
        component_list.Append<v1_orders::MakeOrder>();
        component_list.Append<v1_orders::GetOrders>();
        component_list.Append<v1_orders::CancelOrder>();
    }
}