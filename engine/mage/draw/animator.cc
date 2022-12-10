#include "animator.h"

namespace mage::draw {
    void animator::tick() {
        disable_all();
        frames[active_frame]->enabled = true;
        ++next_cycle;
        if (next_cycle >= period) {
            next_cycle = 0;
            ++active_frame;
            if (active_frame >= frames.size()) active_frame = 0;
        }
    }

    auto anim_serz = mage::data::register_serializable<animator, entity::component, entity::behaviour>("mage::draw::animator");
}
