#include "collidable.h"
#include "mage/data/format.h"
#include "mage/entity/events.h"
#include "mage/entity/scene.h"

namespace mage::collide {
    math::aabb collider_holder::get_bounding_box() const {
        return entity::may_have_box::aggregate(colliders.begin(), colliders.end());
    }

    std::set<collidable *> collider_holder::get_intersecting_collidables(const math::mat3& et, entity::entity &en) {
        auto res = std::set<collidable *>();

        for (const auto& ent : en.get_scene()->get_entities_in_box<collidable>(et * get_bounding_box())) {
            if (ent == &en) continue;
            for (const auto& tc : ent->lookup_components<collidable>()) {
                for (const auto& tcc : tc->get_colliders()) {
                    for (const auto& occ : get_colliders()) {
                        if (occ.world_collider(et).overlaps(tcc.world_collider(ent->world_transform()))) {
                            res.insert(tc);
                            goto nextc;
                        }
                    }
                }
nextc:
                ;
            }
        }

        return res;
    }

    std::set<collidable *> collidable::get_intersecting_collidables(const math::mat3& extra) {
        return collider_holder::get_intersecting_collidables(get_parent_entity()->world_transform() * extra, *get_parent_entity());
    }

    auto collidable_serz = data::register_serializable<collidable, entity::component>("mage::collide::collidable");
}
