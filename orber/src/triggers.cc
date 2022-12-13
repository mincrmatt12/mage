#include "triggers.h"
#include "mage/data/format.h"
#include "mage/entity/scene.h"
#include "playscene.h"

namespace orber {
    level_end_trigger::level_end_trigger(mage::collide::trigger& t) {
        t.touched().register_handler(*this);
    }
    squished_trigger::squished_trigger(mage::collide::trigger& t) {
        t.touched().register_handler(*this);
    }

    void level_end_trigger::on(const mage::collide::trigger_event &e) {
        auto &pdat = get_parent_entity()->get_scene()->lookup_system<player_data>();
        if (e.because->get_parent_entity() == pdat.get_player()) {
            // Tell the level controller to finish the level if ready
            auto &ldat = get_parent_entity()->get_scene()->lookup_system<level_data>();
            ldat.complete_level();
        }
    }

    auto let_serz = mage::data::register_serializable<level_end_trigger, mage::entity::component>("orber::level_end_trigger");

    void squished_trigger::on(const mage::collide::trigger_event &e) {
        auto &pdat = get_parent_entity()->get_scene()->lookup_system<player_data>();
        if (e.because->get_parent_entity() == pdat.get_player()) {
            pdat.damage_player(3, true);
        }
    }

    auto sqw_serz = mage::data::register_serializable<squished_trigger, mage::entity::component>("orber::squished_trigger");
}
