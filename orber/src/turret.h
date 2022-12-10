#pragma once

#include "mage/entity/component.h"
#include "mage/prefab/prefab.h"
#include "bullet.h"

namespace orber {
	// Fires a single bullet with an arbitrary appearance (by prefab), in the +x direction (after local
	// rotation) and with an arbitrary set of fired_bullet parameters (ignoring persistent)
	struct turret : mage::entity::behaviour {
		struct params_t : mage::data::params_base {
			fired_bullet::kind bullet_type;
			hazard::params_t bullet_damage;
			mage::data::shared_ref<const mage::prefab::entity_factory> bullet_appearance;

			double period = 2;
			double offset = 0;
			bool start_enabled = true;

			double vel = 0.2;

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(bullet_type),
				POD_FIELD(bullet_appearance),
				POD_FIELD(bullet_damage),

				POD_OPT_FIELD(period),
				POD_OPT_FIELD(start_enabled),
				POD_OPT_FIELD(offset),

				POD_OPT_FIELD(vel)
			);
		};

		turret(fired_bullet::kind typ, const hazard::params_t &dmg, const std::shared_ptr<const mage::prefab::entity_factory> bullet_appearance, double period=2, double vel=0.3, double offset=0) : 
			period(period), vel(vel), bg(std::make_shared<fired_bullet>(fired_bullet::params_t{typ, dmg})), bullet_appearance(bullet_appearance), remaining_time(offset) {}

		static std::shared_ptr<turret> create_from_params(const params_t& pms, mage::data::serializer &s) {
			auto x = std::make_shared<turret>(pms.bullet_type, pms.bullet_damage, s.resolve_reference(pms.bullet_appearance), pms.period, pms.vel);
			x->set_enabled(pms.start_enabled);
			return x;
		}

		double period = 2;
		double vel = 0.3;

	protected:
		void tick() override;

	private:
		std::shared_ptr<fired_bullet> bg;
		std::shared_ptr<const mage::prefab::entity_factory> bullet_appearance;
		double remaining_time = 0;
	};

	struct turret_builder : mage::prefab::entity_factory {
		struct params_t : mage::data::params_base {
			turret::params_t turret;
			mage::data::shared_ref<const mage::prefab::entity_factory> base;
			mage::data::shared_ref<const mage::prefab::entity_factory> gun;

			double gun_offset = 1.3;

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(turret),
				POD_FIELD(base),
				POD_FIELD(gun),
				POD_OPT_FIELD(gun_offset)
			);
		};

		static std::shared_ptr<turret_builder> create_from_params(const params_t& pms, mage::data::serializer &s) {
			return std::shared_ptr<turret_builder>(new turret_builder(pms, s));
		}

		void build(std::shared_ptr<mage::entity::entity> &on) const override;
		bool supports_layering() const override {return false;}

	private:
		turret_builder(const params_t& pt, mage::data::serializer& s);

		std::shared_ptr<const mage::prefab::entity_factory> turret_base;
		std::shared_ptr<const mage::prefab::entity_factory> turret_gun;

		double gun_offset;
		fired_bullet::kind typ; 
		const hazard::params_t dmg; 
		const std::shared_ptr<const mage::prefab::entity_factory> bullet_appearance; 
		double period=2; 
		double offset=0;
		double vel=0.3;
	};
}
