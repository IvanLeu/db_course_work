#include "append_warehouse.h"
#include "v1_warehouse.h"

namespace cake::handlers 
{
    void AppendWarehouse(userver::components::ComponentList& component_list) {
        component_list.Append<v1_warehouse::BatchImportIngredients>();
    }
}