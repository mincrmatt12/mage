#pragma once

#include "mage/entity/system.h"
#include "mage/math/vec.h"

namespace mage::phys {
	struct physics_params : entity::game_system {
		math::vec2 gravity;
	};
}
