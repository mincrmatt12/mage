#include "trigger.h"
#include "mage/entity/scene.h"
#include "mage/data/format.h"

namespace mage::collide {
    void trigger::tick() {
        in_collision = collider_holder::get_intersecting_collidables(get_parent_entity()->world_transform(), *get_parent_entity());
        for (auto& x : in_collision) {
            trigger_event evt {
                .src = this,
                .because = x
            };
            events.fire(evt);
        }
    }

    auto trigger_serz = data::register_serializable<trigger, entity::component, entity::behaviour>("mage::collide::trigger");
}
