#include "turret.h"
#include "mage/prefab/loader.h"
#include "mage/ui/environment.h"

namespace orber {
    void turret::tick() {
        this->remaining_time += mage::ui::global_environment_cfg.timebase->delta_t_seconds();
        if (this->remaining_time >= period) {
            this->remaining_time = 0;

            // Spawn a bullet

            // Work out the facing direction.
            mage::math::vec2 facing = get_parent_entity()->world_transform() * mage::math::vec3(1, 0, 0);
            bg->params.initial_velocity = facing.normalize() * vel;

            mage::prefab::instance is {
                .efs = {bullet_appearance, bg},
                .position = get_parent_entity()->world_position()
            };

            get_parent_entity()->get_scene()->spawn_tree(is.create_entity_tree());
        }
    }

    auto turret_serz = mage::data::register_serializable<turret, mage::entity::component, mage::entity::behaviour>("orber::turret");

    turret_builder::turret_builder(const params_t& pms, mage::data::serializer &s) :
        turret_base(s.resolve_reference(pms.base)),
        turret_gun(s.resolve_reference(pms.gun)),
        gun_offset(pms.gun_offset),
        typ(pms.turret.bullet_type),
        dmg(pms.turret.bullet_damage),
        bullet_appearance(s.resolve_reference(pms.turret.bullet_appearance)),
        period(pms.turret.period),
        offset(pms.turret.offset),
        vel(pms.turret.vel) {}

    void turret_builder::build(std::shared_ptr<mage::entity::entity> &on) const {
        on = turret_base->complete_build();
        auto gun = turret_gun->complete_build();
        gun->position().x = gun_offset;
        gun->create_component<turret>(typ, dmg, bullet_appearance, period, vel, offset);
        gun->set_parent(on.get());
    }

    auto turret_b_serz = mage::data::register_serializable<turret_builder, mage::prefab::entity_factory>("orber::turret_builder");
}
