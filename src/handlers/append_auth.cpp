#include "append_auth.h"
#include "v1_auth.h"

namespace cake::handlers 
{
    void AppendAuth(userver::components::ComponentList& component_list) {
        component_list.Append<v1_auth::Register>();
        component_list.Append<v1_auth::Login>();
    }
}