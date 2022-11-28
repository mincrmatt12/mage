#include "component.h"

namespace mage::entity {
    void component::attach(std::weak_ptr<entity> new_parent) {
        parent = new_parent;
        on_attach();
    }
}
