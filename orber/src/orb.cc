#include "orb.h"
#include "mage/data/format.h"
#include <iostream>
#include <mage/asset/mgr.h>

namespace orber {
    void orb::on(const mage::collide::trigger_event &e) {
        auto &pdat = get_parent_entity()->get_scene()->lookup_system<player_data>();
        // Has the player collected the orb?
        if (e.because->get_parent_entity() == pdat.get_player()) {
            get_parent_entity()->get_scene()->lookup_system<level_data>().on_orb_collected();
            // Kill our parent entity.
            get_parent_entity()->kill();
        }
    }

    void orb::tick() {}

    orb::orb(mage::collide::trigger& t) {
        t.touched().register_handler(*this);
    }

    void orb_location::on_attach() {
        get_parent_entity()->run_once_spawned([&](entity *e){
            e->get_scene()->lookup_system<level_data>().level_restarted().register_handler(*this);
        });
    }

    void orb_location::on(const level_restarted_event &e) {
        if (!the_orb.expired()) the_orb.lock()->kill();

        auto orb_generator = mage::asset::asset_manager::default_instance().load<mage::prefab::entity_factory>(orb_pfb);
        std::shared_ptr<mage::entity::entity> new_orb;
        orb_generator->build(new_orb);
        the_orb = new_orb;
        new_orb->set_parent(get_parent_entity());
        get_parent_entity()->get_scene()->spawn_tree(new_orb);
    }

    auto orb_serz = mage::data::register_serializable<orb, mage::entity::component, mage::entity::behaviour>("orber::orb");
    auto orb_l_serz = mage::data::register_serializable<orb_location, mage::entity::component>("orber::orb_location");
}
