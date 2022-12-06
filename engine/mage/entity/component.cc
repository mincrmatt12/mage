#include "component.h"
#include "entity.h"

namespace mage::entity {
    void component::attach(entity * new_parent) {
        if (parent != nullptr) throw std::runtime_error("component already attached to entity!");
        parent = new_parent;
        on_attach();
    }
    void behaviour::on_attach() {
        get_parent_entity()->ticked().register_handler(*this);
    }
} 
