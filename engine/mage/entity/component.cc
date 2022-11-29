#include "component.h"

namespace mage::entity {
    void component::attach(entity * new_parent) {
        if (parent != nullptr) throw std::runtime_error("component already attached to entity!");
        parent = new_parent;
        on_attach();
    }
}
