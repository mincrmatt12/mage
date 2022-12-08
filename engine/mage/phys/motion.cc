#include "motion.h"
#include "mage/data/format.h"
#include "mage/entity/scene.h"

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
        (void)params; // todo

        // TODO: check on ground for gravity
        //
        // TODO: transform velocity vector to make it in local coordinates (global version is world coords)
        
        // If velocity is zero, do nothing
        if (velocity.length() < math::small) return;

        // Otherwise, get all colliders.
        auto our_collidables = get_parent_entity()->lookup_components<collide::collidable>();

        if (our_collidables.first == our_collidables.second) {
            // We have no collision, just move by the velocity
            this->get_parent_entity()->position() += velocity;
            return;
        }

        // Otherwise, start the collision loop
        auto active_vel = velocity; int iterations = 0;
        while (active_vel.length() > math::small) {
            ++iterations;
            if (iterations > 10) return; // give up if stuck
            // PHASE I: find all potential collisions
            std::vector<collision_record> detected_collisions;

            auto world_box = get_parent_entity()->world_transform() * get_parent_entity()->get_bounding_box();
            auto end_box = world_box; end_box.offset(active_vel);

            auto possible_entities = get_parent_entity()->get_scene()->get_entities_in_box(math::aabb::encompass(world_box, end_box));

            // For all entities that we might pass through...
            for (auto &ent : possible_entities) {
                if (ent == get_parent_entity()) continue; // that aren't us...
                auto their_collidables = ent->lookup_components<collide::collidable>();
                // for all the collidables they have...
                for (auto x = their_collidables.first; x != their_collidables.second; ++x) {
                    // against all our collidables...
                    for (auto y = our_collidables.first; y != our_collidables.second; ++y) {
                        auto xc = (collide::collidable *)x->second.get();
                        auto yc = (collide::collidable *)y->second.get();

                        // for all our colliders ...
                        for (auto oc : yc->get_colliders()) {
                            // against all their colliders...
                            for (auto tc : xc->get_colliders()) {
                                // that are on the same layer...
                                if (oc.layer != tc.layer) continue;
                                collision_record potential{
                                    .src = yc,
                                    .tgt = xc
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
                        goto break_inner;
                }
            }
break_inner:;
        }

        this->get_parent_entity()->position() += active_vel;
    }

    auto sim_motion_serz = data::register_serializable<simulated_motion, entity::component, entity::behaviour>("mage::phys::simulated_motion");
}
