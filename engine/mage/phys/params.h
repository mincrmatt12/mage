#pragma once

#include "mage/entity/system.h"
#include "mage/math/vec.h"

namespace mage::phys {
	struct physics_params : entity::game_system {
		using entity::game_system::game_system;

		// Global gravitational acceleration, in units/s^2
		math::vec2 gravity;
	};
}
