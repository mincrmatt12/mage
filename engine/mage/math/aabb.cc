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

    bool aabb::inside(const vec2& pt) const noexcept {
        return (min().x <= pt.x && pt.x <= max().x) && (min().y <= pt.y && pt.y <= max().y);
    }

    bool aabb::inside(const aabb& o) const noexcept {
        return inside(o.min()) && inside(o.max());
    }

    bool aabb::overlaps(const aabb& o) const noexcept {
        if (o.max().x < min().x) return false;
        if (o.max().y < min().y) return false;
        if (o.min().x > max().x) return false;
        if (o.min().y > max().y) return false;
        return true;
    }

    bool aabb::enlarge_to_contain(const aabb& o) {
        bool a = enlarge_to_contain(o.min());
        bool b = enlarge_to_contain(o.max());
        return a || b;
    }

    bool aabb::enlarge_to_contain(const vec2& pt) {
        if (inside(pt)) return false;
        (*this) = from_min_max(
            {std::min(min().x, pt.x), std::min(min().y, pt.y)},
            {std::max(max().x, pt.x), std::max(max().y, pt.y)}
        );
        return true;
    }

    aabb operator*(const mat3& tr, const aabb& other) {
        aabb base = aabb::from_min_max(tr * other.min(), tr * other.max());
        base.enlarge_to_contain(tr * other.top());
        base.enlarge_to_contain(tr * other.right());
        return base;
    }

    aabb aabb::clip(const aabb& inside) const noexcept {
        if (inside.inside(*this)) return *this;
        if (this->inside(inside)) return inside;

        return from_min_max(
            {std::max(min().x, inside.min().x), std::max(min().y, inside.min().y)},
            {std::min(max().x, inside.max().x), std::min(max().y, inside.max().y)}
        );
    }
}
