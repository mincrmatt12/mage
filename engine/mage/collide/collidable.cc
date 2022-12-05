#include "collidable.h"

namespace mage::collide {
    math::aabb collidable::get_bounding_box() const {
        return entity::may_have_box::aggregate(colliders.begin(), colliders.end());
    }
}
