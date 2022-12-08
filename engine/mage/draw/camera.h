#pragma once

#include "mage/math/mat.h"
#include "mage/math/aabb.h"
#include "mage/entity/component.h"

namespace mage::draw {
	struct camera {
		math::mat3 view_transform;  // Transform _from_ world-space to view space.
		math::aabb clipping;        // Clipping box in _view_ space.

		bool adjust_to_viewport = true;
		bool preserve_width = true; // If false, we preserve height instead.

		const math::aabb world_clip_box() const {
			return view_transform.inverse() * clipping;
		}
	};

	struct local_camera : entity::component {
		camera referencing; // Set parameters here.
		
		camera get_transformed();

		void on_attach() override {};
	};
}
