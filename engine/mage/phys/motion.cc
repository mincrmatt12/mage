#include "motion.h"
#include "mage/data/format.h"
#include "mage/entity/scene.h"
#include "mage/ui/environment.h"

namespace mage::phys {
    struct collision_record {
        double offs;
        collide::collidable *src, *tgt;
        math::vec2 normal;

        auto operator<=>(const collision_record& o) const {
            return offs <=> o.offs;
        }
    };

    void simulated_motion::tick() {
        // Get physics parameters from the scene
        const auto& params = get_parent_entity()->get_scene()->lookup_system<physics_params>();

        // Otherwise, get all colliders.
        auto our_collidables = get_parent_entity()->lookup_components<collide::collidable>();

        auto dt = mage::ui::global_environment_cfg.timebase->delta_t_seconds();

        if (has_gravity) {
            if (is_on_ground) {
                accumulated_gravity = 0;
            }
            // Check on-ground
            is_on_ground = false;
            if (accumulated_gravity.dot(params.gravity) > 0) {
                for (const auto& oc : our_collidables) {
                    for (const auto* tc : oc->get_intersecting_collidables(math::mat3::translate(params.gravity * dt * dt))) {
                        if (response->will_ignore(*oc, *tc)) continue;
                        is_on_ground = true;
                        break;
                    }
                }
            }

            if (!is_on_ground) {
                accumulated_gravity += params.gravity * dt;
            }
        }

        auto effective_vel = effective_velocity() * dt;
        
        // If velocity is zero, do nothing
        if (effective_vel.length() < math::small) return;

        if (our_collidables.empty()) {
            // We have no collision, just move by the velocity
            this->get_parent_entity()->position() += effective_vel;
            return;
        }

        // Otherwise, start the collision loop
        auto active_vel = effective_vel; int iterations = 0;
        while (active_vel.length() > math::small) {
            ++iterations;
            if (iterations > 10) return; // give up if stuck
            // PHASE I: find all potential collisions
            std::vector<collision_record> detected_collisions;

            auto world_box = get_parent_entity()->world_transform() * get_parent_entity()->get_bounding_box();
            auto end_box = world_box; end_box.offset(active_vel);

            auto possible_entities = get_parent_entity()->get_scene()->get_entities_in_box<collide::collidable>(math::aabb::encompass(world_box, end_box));

            // For all entities that we might pass through...
            for (auto &ent : possible_entities) {
                if (ent == get_parent_entity()) continue; // that aren't us...
                auto their_collidables = ent->lookup_components<collide::collidable>();
                // for all the collidables they have...
                for (auto x : their_collidables) {
                    // against all our collidables...
                    for (auto y : our_collidables) {
                        // for all our colliders ...
                        for (auto oc : y->get_colliders()) {
                            // against all their colliders...
                            for (auto tc : x->get_colliders()) {
                                // that are on the same layer...
                                collision_record potential{
                                    .src = y,
                                    .tgt = x
                                };
                                // if a collision occurs...
                                if (oc.world_collider(get_parent_entity()->world_transform()).scan(tc.world_collider(ent->world_transform()), active_vel, potential.offs, potential.normal)) {
                                    // record it in the list.
                                    detected_collisions.push_back(potential);
                                }
                            }
                        }
                    }
                }
            }

            // PHASE II: handle one of them
            if (detected_collisions.empty()) break; // no more collisions, use rest of active_vel

            // find the one closest to us
            std::sort(detected_collisions.begin(), detected_collisions.end());

            // Keep track of if a collision actually occured
            bool ignore_flag = false;

            // Try and find a collision that the responder object doesn't ignore.
            auto old_pos = get_parent_entity()->position();
            for (auto &collision : detected_collisions) {
                math::vec2 out_vel = active_vel * (1 - collision.offs);
                math::vec2 new_vel = velocity;
                
                get_parent_entity()->position() = old_pos + collision.offs * active_vel;
                switch (response->respond(*collision.src, *collision.tgt, out_vel, new_vel, collision.normal)) {
                    case response_type::Ignore:
                        // ignoring collision, try next one
                        continue;
                    case response_type::ReactedWithNewVelocity:
                        velocity = new_vel;
                    case response_type::Reacted:
                        active_vel = out_vel;
                        break;
                }

                ignore_flag = true;

                if (!has_gravity) break;

                new_vel = accumulated_gravity;
                out_vel = 0;

                // Handle gravity now too.
                if (response->respond(*collision.src, *collision.tgt, out_vel, new_vel, collision.normal, false) == response_type::ReactedWithNewVelocity) {
                    accumulated_gravity = new_vel;
                }

                break;
            }

            // If all collisions were ignored, no motion actually took place (i.e. the active_vel wasn't updated) so we do it here instead.
            if (!ignore_flag) {
                get_parent_entity()->position() = old_pos + active_vel;
                active_vel = 0;
            }
        }

        this->get_parent_entity()->position() += active_vel;
    }

    auto sim_motion_serz = data::register_serializable<simulated_motion, entity::component, entity::behaviour>("mage::phys::simulated_motion");
}
