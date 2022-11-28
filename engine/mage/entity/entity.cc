#include "entity.h"

namespace mage::entity {
    void entity::attach_component(const std::shared_ptr<component> &new_component) {
        auto * comp = new_component.get();
        components.insert(std::make_pair(std::type_index(typeid(*comp)), new_component));
        comp->attach(weak_from_this());
    }

    component * entity::lookup_component(const std::type_info& component_type) {
        if (!components.contains(component_type)) return nullptr;
        return (*components.lower_bound(component_type)).second.get();
    }
    const component * entity::lookup_component(const std::type_info& component_type) const {
        if (!components.contains(component_type)) return nullptr;
        return (*components.lower_bound(component_type)).second.get();
    }
}
