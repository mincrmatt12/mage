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
        get_parent_entity()->run_once_spawned([&](auto){
            if (this->p_enabled) on_enable();
            else on_disable();
        });
    }
    void behaviour::set_enabled(bool x) {
        if (get_parent_entity() && get_parent_entity()->is_alive()) {
            if (p_enabled == x) return;
            p_enabled = x;
            if (x) on_enable();
            else   on_disable();
        }
        else {
            p_enabled = x;
        }
    }
} 
