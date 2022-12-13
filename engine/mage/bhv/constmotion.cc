#include "constmotion.h"
#include "mage/data/format.h"
#include "mage/entity/entity.h"
#include <numbers>
#include "mage/entity/scene.h"
#include "mage/ui/environment.h"

namespace mage::bhv {
    math::vec2 constant_motion::compute() {
        double linear_t = get_parent_entity()->get_scene()->seconds_since_start() - start;
        double scaled_t = fmod(linear_t, params.period) / params.period;
        switch (params.func) {
            case motion_function::Sinusoid:
                return (params.max - params.min) * (sin(scaled_t * 2 * std::numbers::pi) + 1) / 2 + params.min;
            case motion_function::Linear:
                return params.min * linear_t;
            case motion_function::LinearRepeating:
                return (scaled_t < 0.5 ? (2 * scaled_t) : (1 - (scaled_t - 0.5) * 2)) * (params.max - params.min) + params.min;
            case motion_function::LinearLooping:
                return scaled_t * (params.max - params.min) + params.min;
        }
    }

    void constant_motion::on_enable() {
        start = get_parent_entity()->get_scene()->seconds_since_start();
        last = compute();
    }

    void constant_motion::tick() {
        math::vec2 current;
        switch (params.direction) {
            case motion_direction::Position:
                current = get_parent_entity()->position(); break;
            case motion_direction::Scale:
                current = get_parent_entity()->scale(); break;
            case motion_direction::Angle:
                current = {get_parent_entity()->angle(), 0}; break;
        }
        auto last = std::exchange(this->last, compute());
        if (params.relative) current += (this->last - last);
        else current = this->last;
        switch (params.direction) {
            case motion_direction::Position:
                get_parent_entity()->position() = current; break;
            case motion_direction::Scale:
                get_parent_entity()->scale() = current; break;
            case motion_direction::Angle:
                get_parent_entity()->angle() = current.x; break;
        }
    }

    auto cm_serz = mage::data::register_serializable<constant_motion, entity::behaviour, entity::component>("mage::bhv::constant_motion");
}
