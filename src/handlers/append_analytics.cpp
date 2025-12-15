#include "append_analytics.h"
#include "v1_analytics.h"

namespace cake::handlers 
{
    void AppendAnalytics(userver::components::ComponentList& component_list) {
        component_list.Append<v1_analytics::GetAnalytics>();
    }
}