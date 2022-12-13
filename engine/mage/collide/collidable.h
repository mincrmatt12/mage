#pragma once

#include <mage/entity/component.h>
#include <mage/entity/entity.h>
#include <mage/util/iters.h>
#include "collider.h"
#include "mage/entity/volume.h"

namespace mage::collide {
	// Common base of collidable and trigger; holds collider instances while implementing get/has bounding box.
	struct collider_holder : entity::may_have_box {
		collider& add_collider(const collider& c) {
			colliders.push_back(c);
			return colliders.back();
		}
		collider& add_collider(collider&& c) {
			colliders.push_back(std::move(c));
			return colliders.back();
		}

		auto get_colliders() {
			return util::subrange(colliders.begin(), colliders.end());
		}

		auto get_colliders() const {
			return util::subrange(colliders.begin(), colliders.end());
		}

		bool has_bounding_box() const override {return !colliders.empty();}
		math::aabb get_bounding_box() const override;
	protected:
		~collider_holder() = default;

		// Return all collidables in the world which are intersecting with us. 
		std::set<struct collidable *> get_intersecting_collidables(const math::mat3& world_offset, entity::entity& sc);

		std::list<collider> colliders;
	};

	// Declares an entity as having some collision, made up of a list of collider objects.
	struct collidable : entity::component, collider_holder {
		// Return all collidables in the world which are intersecting with us. 
		std::set<collidable *> get_intersecting_collidables(const math::mat3& offset = {});

		bool has_bounding_box() const override {
			return collider_holder::has_bounding_box();
		}
		math::aabb get_bounding_box() const override {
			return collider_holder::get_bounding_box();
		}

		using params_t = data::wrapper_params<std::list<collider>>;
		static std::shared_ptr<collidable> create_from_params(const params_t& pms, data::serializer&) {
			auto res = std::make_shared<collidable>();
			for (auto& x : pms) res->add_collider(std::move(x));
			return res;
		}
	private:
		void on_attach() override {};
	};
}
