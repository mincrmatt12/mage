#pragma once

#include "mage/math/mat.h"
#include "mage/math/aabb.h"
#include "mage/entity/component.h"
#include "mage/data/pod.h"

namespace mage::draw {
	struct camera {
		math::mat3 view_transform;  // Transform _from_ world-space to view space.
		math::aabb clipping;        // Clipping box in _view_ space.

		bool adjust_to_viewport = true;
		bool preserve_both = true;
		bool preserve_width = true; // If false, we preserve height instead.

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
