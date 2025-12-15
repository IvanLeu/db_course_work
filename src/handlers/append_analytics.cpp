#include "append_analytics.hpp"
#include "v1_analytics.hpp"

namespace cake::handlers 
{
    void AppendAnalytics(userver::components::ComponentList& component_list) {
        component_list.Append<v1_analytics::GetAnalytics>();
    }
}