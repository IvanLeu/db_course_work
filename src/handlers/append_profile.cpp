#include "append_profile.h"
#include "v1_profile.h"

namespace cake::handlers 
{
    void AppendProfile(userver::components::ComponentList& component_list) {
        component_list.Append<v1_profile::GetProfile>();
    }
}