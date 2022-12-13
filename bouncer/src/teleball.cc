#include "teleball.h"
#include "mage/data/format.h"
#include "playscene.h"

#include <mage/entity/scene.h>

namespace bouncer {
    mage::phys::response_type tele_collision_response::respond(mage::collide::collidable &moving_object, mage::collide::collidable &hit_object, mage::math::vec2 &eph_vel_vec, mage::math::vec2 &cont_vel_vec, const mage::math::vec2 &normal, bool id) {
               if (moving_object.get_parent_entity()->is_alive()) {
                       auto surface_type = ball_interaction_type::lookup_on(*hit_object.get_parent_entity());

                       switch (surface_type) {
                               case ball_interaction_type::Death:
                                       moving_object.get_parent_entity()->get_scene()->lookup_system<player_data>().fail_level(level_failed_event::ReasonFiredAtDeath);
                                       break;
                               case ball_interaction_type::Bounce:
                                  return bonc.respond(moving_object, hit_object, eph_vel_vec, cont_vel_vec, normal, id);
                               case ball_interaction_type::Normal:
                                       break;
                       }
                       moving_object.get_parent_entity()->get_scene()->lookup_system<player_data>().teleball_hit(moving_object.get_parent_entity()->position());
               }

        return die.respond(moving_object, hit_object, eph_vel_vec, cont_vel_vec, normal, id);
    }

    auto tcr_serz = mage::data::register_serializable<tele_collision_response, mage::phys::collision_response>("bouncer::tele_collision_response");
    auto blr = mage::data::register_serializable<ball_interaction_type, mage::entity::component>("bouncer::ball_interaction_type");

    ball_interaction_type::kind ball_interaction_type::lookup_on(const mage::entity::entity& e) {
        if (auto p = e.lookup_component<ball_interaction_type>()) return p->type;
        return Normal;
    }
}
