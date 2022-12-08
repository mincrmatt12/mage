#include "collidable.h"
#include "mage/data/format.h"
#include "mage/entity/events.h"

namespace mage::collide {
    math::aabb collidable::get_bounding_box() const {
        return entity::may_have_box::aggregate(colliders.begin(), colliders.end());
    }

    auto collidable_serz = data::register_serializable<collidable, entity::component>("mage::collide::collidable");
}
