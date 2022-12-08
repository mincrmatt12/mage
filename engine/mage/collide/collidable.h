#pragma once

#include <mage/entity/component.h>
#include <mage/entity/entity.h>
#include "collider.h"

namespace mage::collide {
	struct collidable : entity::component {
		collider& add_collider(const collider& c) {
			colliders.push_back(c);
			return colliders.back();
		}
		collider& add_collider(collider&& c) {
			colliders.push_back(std::move(c));
			return colliders.back();
		}
		//void remove_collider(const collider& c);

		// Do not modify the actual array through this
		auto& get_colliders() {
			return colliders;
		}

		math::aabb get_bounding_box() const override;
		bool has_bounding_box() const override {return !colliders.empty();}
	private:
		void on_attach() override {};

		std::list<collider> colliders;
	};
}
