#include "collider.h"
#include <algorithm>
#include <stdexcept>

namespace mage::collide {
    bool collider::scan(const collider& target, const math::vec2& offset, double& travelled, math::vec2& hit_normal) const {
        if (!overlaps_layer(target)) return false;
        if (kind == CollisionBox && target.kind == CollisionBox) {
            auto inflated_box = math::aabb(target.box);
            inflated_box.inflate(box.siz / 2);
            auto origin_pos = box.mid();

            // If we start inside the box, check to see which face we're closest to.
            if (inflated_box.inside(origin_pos)) {
                travelled = 0; // already inside, ignore length

                auto mins = {std::abs(origin_pos.x - inflated_box.min().x),
                             std::abs(origin_pos.x - inflated_box.max().x),
                             std::abs(origin_pos.y - inflated_box.min().y),
                             std::abs(origin_pos.y - inflated_box.max().y)};
                
                auto which = std::min_element(mins.begin(), mins.end());
                switch (std::distance(mins.begin(), which)) {
                    case 0:
                        hit_normal = {-1, 0};
                        break;
                    case 1:
                        hit_normal = {1, 0};
                        break;
                    case 2:
                        hit_normal = {0, -1};
                        break;
                    case 3:
                        hit_normal = {0, 1};
                        break;
                    default:
                        break;
                }
                if (hit_normal.dot(offset) < 0) return true;
            }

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

            bool txo = tx > 0 && tx < 1 && inflated_box.min().y < txp.y && txp.y < inflated_box.max().y;
            bool tyo = ty > 0 && ty < 1 && inflated_box.min().x < typ.x && typ.x < inflated_box.max().x;

            if (txo && (!tyo || tx < ty)) {
                travelled = tx;
                hit_normal = dx > 0 ? math::vec2(-1, 0) : math::vec2(1, 0);
                return true;
            }
            if (tyo && (!txo || ty < tx)) {
                travelled = ty;
                hit_normal = dy > 0 ? math::vec2(0, -1) : math::vec2(0, 1);
                return true;
            }
        }
        else throw std::invalid_argument("not implemented");

        return false;
    }

    bool collider::overlaps(const collider &target) const {
        if (!overlaps_layer(target)) return false;
        if (kind == CollisionBox && target.kind == CollisionBox) {
            return box.overlaps(target.box);
        }
        else if (kind == CollisionCircle && target.kind == CollisionCircle) {
            auto distance = (target.box.mid() - box.mid()).length();
            auto rads = (target.box.siz / 2).length() + (box.siz / 2).length();
            return std::abs(distance) < rads;
        }
        else throw std::invalid_argument("not implemented");
    }
}
