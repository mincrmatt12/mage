#pragma once

#include "mage/math/mat.h"
#include "mage/math/aabb.h"

namespace mage::draw {
	struct camera {
		math::mat3 view_transform;  // Transform _from_ world-space to view space.
		math::aabb clipping;        // Clipping box in _view_ space.

		const math::aabb world_clip_box() const {
			return view_transform * clipping;
		}
	};
}
