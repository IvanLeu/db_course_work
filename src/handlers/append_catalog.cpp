#include "append_catalog.hpp"
#include "v1_catalog.hpp"

namespace cake::handlers 
{

void AppendCatalog(userver::components::ComponentList& component_list) {
    component_list.Append<v1_catalog::GetCakes>();
    component_list.Append<v1_catalog::AddCake>();
}

}