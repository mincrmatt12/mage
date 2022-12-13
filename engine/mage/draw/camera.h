#pragma once

#include "mage/math/mat.h"
#include "mage/math/aabb.h"
#include "mage/entity/component.h"
#include "mage/data/pod.h"

namespace mage::draw {
	struct camera {
		math::mat3 view_transform;  // Transform _from_ world-space to view space.
		math::aabb clipping;        // Clipping box in _view_ space.

		bool adjust_to_viewport = true; // If true, we will attempt to preserve the aspect ratio of the clipping box by adjusting the height of the clipping box.
		bool preserve_both = true; // If true, we adjust either axis of the clipping box to ensure the entire scene is in frame at all times. Useful for games with
								   // fixed borders.
		bool preserve_width = true; // If false, and preserve_both is not set, we maintain the height instead of the width.

		// Compute the clipping box in world-space. This is _not_ an exact transform, rather it is the smallest axis-aligned box containing the ideal affine-transformed
		// view box.
		const math::aabb world_clip_box() const {
			return view_transform.inverse() * clipping;
		}

		MAKE_POD_FRIEND_LOADER(camera,
			POD_FIELD(view_transform),
			POD_FIELD(clipping),

			POD_OPT_FIELD(adjust_to_viewport),
			POD_OPT_FIELD(preserve_both),
			POD_OPT_FIELD(preserve_width)
		);
	};

	// Helper component which automatically computes a properly world-transformed camera with positioning relative to the entity. Useful for
	// games with cameras following a player around.
	struct local_camera : entity::component {
		camera referencing; // Set parameters here.
		using params_t = data::wrapper_params<camera>;
		
		camera get_transformed();

		static std::shared_ptr<local_camera> create_from_params(const params_t& pms, data::serializer&) {
			auto res = std::make_shared<local_camera>();
			res->referencing = pms;
			return res;
		}
	protected:
		void on_attach() override {};
	};
}
