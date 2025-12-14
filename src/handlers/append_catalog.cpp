#include "append_catalog.h"
#include "v1_catalog.h"

namespace cake::handlers 
{

void AppendCatalog(userver::components::ComponentList& component_list) {
    component_list.Append<v1_catalog::GetCakes>();
    component_list.Append<v1_catalog::AddCake>();
}

}