#pragma once

#include "mage/entity/entity.h"
#include "mage/entity/volume.h"
#include <mage/entity/component.h>
#include <mage/math/aabb.h>
#include <mage/data/pod.h>

namespace mage::collide {
	struct collider final : entity::must_have_box {
		enum collision_type {
			CollisionBox
			// There were plans to add more collision types (like circles) but I ran out of time.
			// The enum still exists in case I ever decide to continue MAGE
		} kind = CollisionBox;

		// Like renderers, collision boxes are specified relative to their containing entity.
		math::aabb box;  

		// Which collision layer is this collider on? This represents the lowest layer it occupies.
		int16_t layer = 0;
		// How many collision layers tall is the collider?
		int16_t depth = 1;

		// If set to true, the entire entity transform will be applied to a given collider
		// (instead of just translation). Of course, colliders are still axis-aligned, but in cases where
		// growing to contain the rotated bounding volume makes sense (for example, no rotations), this
		// option exists.
		bool honors_transform = false;

		MAKE_POD_FRIEND_LOADER(collider,
			POD_FIELD(kind),
			POD_FIELD(box),
			POD_OPT_FIELD(layer),
			POD_OPT_FIELD(depth),
			POD_OPT_FIELD(honors_transform)
		);

		constexpr collider(collision_type kind, const math::aabb& box) : kind(kind), box(box) {}
		constexpr collider(const math::aabb& box) : box(box) {}
		collider() {}

		// Does the given collider overlap
		bool overlaps(const collider& other) const;
		// Is the given point inside this collider.
		bool inside(const math::vec2& other) const;

		// Does the give collider share layers with us?
		bool overlaps_layer(const collider& other) const {
			return !(layer + depth <= other.layer || layer >= other.layer + other.depth);
		}

		// Finds the longest subsegment of a given offset vector that this collider can travel before (possibly) hitting
		// the target collider. If no collision would take place, returns false. Otherwise, returns true and sets 
		// travelled to the fraction of offset that can be safely travelled and hit_normal to a normal vector corresponding
		// to which face of the target collider was hit.
		bool scan(const collider& target, const math::vec2& offset, double& travelled, math::vec2& hit_normal) const;

		math::aabb get_bounding_box() const override {
			return box;
		}

		// Transform the collider into world space using the given transform.
		collider world_collider(const math::mat3& world_transform) const {
			auto result_box = box;
			if (honors_transform) result_box = world_transform * result_box;
			else {
				math::vec3 delta = world_transform * box.mid();
				result_box.pos += (delta - box.mid());
			}
			auto result = *this;
			result.box = result_box;
			return result;
		}
	};

	MAKE_ENUM_LOADER(collider::collision_type,
		ENUM_MEMBER(CollisionBox)
	);
}
