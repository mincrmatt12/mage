#include "aabb.h"

namespace mage::math {
    aabb aabb::from_min_max(vec2 min, vec2 max) {
        if (min.x > max.x) std::swap(min.x, max.x);
        if (min.y > max.y) std::swap(min.y, max.y);
        return {min, max - min};
    }

    aabb aabb::encompass(const aabb& a, const aabb& b) {
        return from_min_max(
            {std::min(a.min().x, b.min().x), std::min(a.min().y, b.min().y)},
            {std::max(a.max().x, b.max().x), std::max(a.max().y, b.max().y)}
        );
    }
}
