#include "playerbehaviour.h"
#include "mage/data/format.h"
#include "playscene.h"
#include <mage/entity/scene.h>

namespace orber {
    mage::phys::response_type hurt_collision_response::respond(mage::collide::collidable &moving_object, mage::collide::collidable &hit_object, mage::math::vec2 &eph_vel_vec, mage::math::vec2 &cont_vel_vec, const mage::math::vec2 &normal, bool id) {
        if (id) {
            auto &pdat = moving_object.get_parent_entity()->get_scene()->lookup_system<player_data>();
            if (moving_object.get_parent_entity() == pdat.get_player()) {
                if (auto hbox = hit_object.get_parent_entity()->lookup_component<hazard>()) {
                    hbox->on_hit();
                }
            }
            else if (hit_object.get_parent_entity() == pdat.get_player()) {
                if (auto hbox = moving_object.get_parent_entity()->lookup_component<hazard>()) {
                    hbox->on_hit();
                }
            }
        }
        return base->respond(moving_object, hit_object, eph_vel_vec, cont_vel_vec, normal, id);
    }

    void hazard::on_hit() {
        if (get_parent_entity()->is_dead()) return;
        auto &pdat = get_parent_entity()->get_scene()->lookup_system<player_data>();
        if (pdat.damage_player(params.hit_points, params.instakill)) {
            events.fire(mage::event::empty_event{});
            if (params.die_on_impact) get_parent_entity()->kill();
        }
    }

    auto hcr_serz = mage::data::register_serializable<hurt_collision_response, mage::phys::collision_response>("orber::hurt_collision_response");
    auto haz_serz = mage::data::register_serializable<hazard, mage::entity::component>("orber::hazard");
}
