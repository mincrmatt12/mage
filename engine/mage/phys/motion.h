#pragma once

#include "mage/entity/component.h"
#include <memory>
#include "mage/phys/params.h"
#include "response.h"

namespace mage::phys {
	struct simulated_motion : entity::behaviour {
		std::shared_ptr<collision_response> response;
		math::vec2 velocity;
		bool has_gravity;

	protected:
		void tick() override;
	};
}
