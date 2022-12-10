#include "collidable.h"
#include "mage/data/format.h"
#include "mage/entity/events.h"
#include "mage/entity/scene.h"

namespace mage::collide {
    math::aabb collider_holder::get_bounding_box() const {
        return entity::may_have_box::aggregate(colliders.begin(), colliders.end());
    }

    std::set<collidable *> collidable::get_intersecting_collidables(const math::mat3& extra) {
        auto res = std::set<collidable *>();
        auto et = get_parent_entity()->world_transform() * extra;

        for (const auto& ent : get_parent_entity()->get_scene()->get_entities_in_box(et * get_parent_entity()->get_bounding_box())) {
            if (ent == get_parent_entity()) continue;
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

    auto collidable_serz = data::register_serializable<collidable, entity::component>("mage::collide::collidable");
}
