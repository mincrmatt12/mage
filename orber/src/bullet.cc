#include "bullet.h"
#include "mage/data/format.h"
#include "mage/phys/motion.h"
#include <mage/draw/offscreen.h>

namespace orber {
    void fired_bullet::build(std::shared_ptr<mage::entity::entity> &on) const {
        if (on->lookup_component<hazard>() || on->lookup_component<mage::phys::simulated_motion>()) throw std::runtime_error("cannot add motion/hazard to bullet since they exist");

        on->create_component<hazard>(params.hazard);

        static auto global_bouncer = std::make_shared<mage::phys::bounce_response>();
        static auto global_dier = std::make_shared<mage::phys::die_response>();
        auto hcr = std::make_shared<hurt_collision_response>();
        switch (params.type) {
            case SingleBullet:
                hcr->base = global_dier;
                break;
            case DampenedRicochet:
                    //TODO
            case InfiniteBounce:
                hcr->base = global_bouncer;
                break;
        }

        auto * mover = on->create_component<mage::phys::simulated_motion>();
        mover->response = hcr;
        mover->velocity = params.initial_velocity;

        if (!params.persistent) {
            on->create_component<mage::draw::despawn_if_offscreen>(500);
        }
    }

    auto bull_serz = mage::data::register_serializable<fired_bullet, mage::prefab::entity_factory>("orber::fired_bullet");
}
