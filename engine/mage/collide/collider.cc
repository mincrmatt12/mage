#include "collider.h"
#include <stdexcept>

namespace mage::collide {
    bool collider::scan(const collider &target, const math::vec2 &offset, math::vec2 &remaining_offset, math::vec2 &hit_normal) {
        if (kind == CollisionBox && target.kind == CollisionBox) {
            auto inflated_box = math::aabb(box);
            inflated_box.inflate(target.box.siz / 2);
            auto origin_pos = target.box.mid();

            // Work out where ray intersects the inflated_box starting from origin_pos

            double dx = 0, dy = 0;
            if (origin_pos.x < inflated_box.min().x)
                dx = inflated_box.min().x - origin_pos.x;
            else
                dx = -(origin_pos.x - inflated_box.max().x);

            if (origin_pos.y < inflated_box.min().y)
                dy = inflated_box.min().y - origin_pos.y;
            else
                dy = -(origin_pos.y - inflated_box.max().y);

            double tx = dx / offset.x;
            double ty = dy / offset.y;

            math::vec2 txp = origin_pos + offset * tx;
            math::vec2 typ = origin_pos + offset * ty;

            bool txo = tx >= 0 && tx < 1 && inflated_box.min().y <= txp.y && txp.y <= inflated_box.max().y;
            bool tyo = ty >= 0 && ty < 1 && inflated_box.min().x <= typ.x && typ.x <= inflated_box.max().x;

            if (txo && (!tyo || tx < ty)) {
                this->box.pos += offset * tx;
                remaining_offset = offset * (1 - tx);
                hit_normal = dx > 0 ? math::vec2(-1, 0) : math::vec2(1, 0);
                return true;
            }
            if (tyo && (!txo || ty < tx)) {
                this->box.pos += offset * ty;
                remaining_offset = offset * (1 - ty);
                hit_normal = dy > 0 ? math::vec2(0, -1) : math::vec2(0, 1);
                return true;
            }
        }
        else throw std::invalid_argument("not implemented");

        return false;
    }
}
