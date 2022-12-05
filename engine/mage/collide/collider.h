#pragma once

#include "mage/entity/entity.h"
#include "mage/entity/volume.h"
#include <mage/entity/component.h>
#include <mage/math/aabb.h>
#include <mage/data/pod.h>

namespace mage::collide {
	struct collider final : entity::must_have_box {
		enum collision_type {
			CollisionBox,
			CollisionCircle
		} kind = CollisionBox;
		math::aabb box; // circles are inscribed inside the box

		MAKE_POD_FRIEND_LOADER(collider,
			POD_FIELD(kind),
			POD_FIELD(box)
		);

		bool overlaps(collider& other);
		bool inside(const math::vec2& other);

		// Tries to move this collider through offset units, returning false and not updating
		// if no collision occurs, otherwise, moves until impact and writes remaining velocity component
		// into remaining_offset
		bool scan(const collider& target, const math::vec2& offset, math::vec2& remaining_offset, math::vec2& hit_normal);

		math::aabb get_bounding_box() const override {
			return box;
		}
	};

	MAKE_ENUM_LOADER(collider::collision_type,
		ENUM_MEMBER(CollisionBox),
		ENUM_MEMBER(CollisionCircle)
	);
}
