#include "triggers.h"
#include "mage/data/format.h"
#include "mage/entity/scene.h"
#include "playscene.h"

namespace bouncer {
    level_end_trigger::level_end_trigger(mage::collide::trigger& t) {
        t.touched().register_handler(*this);
    }

    void level_end_trigger::on(const mage::collide::trigger_event &e) {
        auto &pdat = get_parent_entity()->get_scene()->lookup_system<player_data>();
        if (e.because->get_parent_entity() == pdat.get_player()) {
            pdat.complete_level();
        }
    }

    auto let_serz = mage::data::register_serializable<level_end_trigger, mage::entity::component>("bouncer::level_end_trigger");

    std::shared_ptr<linked_button_door> linked_button_door::create_from_params(const params_t&x, mage::data::serializer&s) {
        auto res = std::make_shared<linked_button_door>();
        res->door = s.resolve_reference(x.door);
        res->sticky = x.sticky;
        res->inverted = x.inverted;
        res->observing = s.resolve_reference(x.detector);

        return res;
    }

    void linked_button_door::on_attach() {
        behaviour::on_attach();
        get_parent_entity()->run_once_spawned([&](entity *e){
            e->get_scene()->lookup_system<level_data>().level_restarted().register_handler(*this);
        });
    }

    void linked_button_door::on(const level_restarted_event&) {
        update_state(false);
    }

    void linked_button_door::tick() {
        bool state = observing.expired() ? false : observing.lock()->has_intersection();
        if (state) update_state(true);
        else if (!sticky) update_state(false);
    }

    void linked_button_door::update_state(bool present) {
        bool actual = inverted ? !present : present;
        if (actual && (spawned.expired() || spawned.lock()->is_dead())) {
            auto new_ent = door->complete_build();
            new_ent->set_parent(get_parent_entity());
            spawned = new_ent->weak_from_this();
            get_parent_entity()->get_scene()->spawn_tree(new_ent);
        }
        else if (!actual) {
            if (!spawned.expired()) spawned.lock()->kill();
        }
    }

    auto linked_serz = mage::data::register_serializable<linked_button_door, mage::entity::component>("bouncer::linked_button_door");

    void respawner::on_attach() {
        get_parent_entity()->run_once_spawned([&](entity *e){
            e->get_scene()->lookup_system<level_data>().level_restarted().register_handler(*this);
        });
    }

    void respawner::on(const level_restarted_event &e) {
        if (!current.expired()) current.lock()->kill();

        std::shared_ptr<mage::entity::entity> new_ = pfb->complete_build();
        new_->set_parent(get_parent_entity());
        current = new_->weak_from_this();
        get_parent_entity()->get_scene()->spawn_tree(new_);
    }

    auto rsps_serz = mage::data::register_serializable<respawner, mage::entity::component>("bouncer::respawner");

    void spawner::on_enable() {
        auto ent = pfb->complete_build();
        ent->set_parent(get_parent_entity());
        get_parent_entity()->get_scene()->lookup_system<level_data>().level_restarted().register_handler(
            *mage::event::make_one_time_handler<level_restarted_event>([ent = std::weak_ptr(ent)](auto){
            if (auto x = ent.lock()) x->kill();
        }));
        get_parent_entity()->get_scene()->spawn_tree(ent);
    }

    auto spaw_serz = mage::data::register_serializable<spawner, mage::entity::behaviour, mage::entity::component>("bouncer::spawner");
}
