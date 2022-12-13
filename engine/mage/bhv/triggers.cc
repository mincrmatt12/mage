#include "triggers.h"
#include "mage/data/format.h"

namespace mage::bhv {
    void linked_trigger::on_disable() {
        if (recursive_enable) update(false);
    }

    void linked_trigger::tick() {
        for (auto& trig : observing) {
            if (trig.expired()) continue;
            if (!trig.lock()->has_intersection()) continue;
            update(true);
            return;
        }
        update(false);
    }

    void linked_trigger::update(bool state) {
        for (auto &ep : enable_present) {
            if (ep.expired()) continue;
            ep.lock()->set_enabled(state);
        }
        for (auto &ep : enable_absent) {
            if (ep.expired()) continue;
            ep.lock()->set_enabled(!state);
        }
    }

    auto lt_serz = mage::data::register_serializable<linked_trigger, entity::behaviour, entity::component>("mage::bhv::linked_trigger");
}
