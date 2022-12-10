#pragma once

#include "mage/data/serializer.h"
#include "mage/prefab/prefab.h"
#include "playerbehaviour.h"

namespace orber {
	struct fired_bullet : mage::prefab::entity_factory {
		enum kind {
			SingleBullet,
			DampenedRicochet,
			InfiniteBounce
		};

		struct params_t : mage::data::params_base {
			kind type;
			hazard::params_t hazard;
			mage::math::vec2 initial_velocity{};
			bool persistent = false;

			params_t() {}
			params_t(kind t, const hazard::params_t& pt, const mage::math::vec2& iv={}, bool persistent=false) :
				type(t), hazard(pt), initial_velocity(iv), persistent(persistent) {}

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(type),
				POD_FIELD(hazard),
				POD_OPT_FIELD(initial_velocity),
				POD_OPT_FIELD(persistent)
			);
		} params;

		fired_bullet(const params_t& params) : params(params) {}

		static std::shared_ptr<fired_bullet> create_from_params(const params_t& pms, mage::data::serializer&) {
			return std::make_shared<fired_bullet>(pms);
		}

		void build(std::shared_ptr<mage::entity::entity> &on) const override;
	};

	MAKE_ENUM_LOADER(fired_bullet::kind,
		ENUM_MEMBER(SingleBullet),
		ENUM_MEMBER(DampenedRicochet),
		ENUM_MEMBER(InfiniteBounce)
	);
}
