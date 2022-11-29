#pragma once

#include <mage/entity/component.h>
#include <mage/entity/entity.h>
#include "collider.h"

namespace mage::collide {
	struct collidable : entity::with_facets<entity::component, entity::affects_bounding_box> {
		collider& add_collider(const collider& c) {
			colliders.push_back(c);
			return colliders.back();
		}
		collider& add_collider(collider&& c) {
			colliders.push_back(std::move(c));
			return colliders.back();
		}
		void remove_collider(const collider& c);

		const auto& get_colliders() const {
			return colliders;
		}

		math::aabb get_bounding_box() const override;
		bool has_bounding_box() const override {return !colliders.empty();}
	private:
		std::list<collider> colliders;
	};
}
