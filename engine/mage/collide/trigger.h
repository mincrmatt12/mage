#pragma once

#include "mage/collide/collidable.h"
#include "mage/entity/component.h"

namespace mage::collide {
	struct trigger_event {
		struct trigger * src;
		collidable * because;
	};

	// Nonsolid collider which fires an event when something is overlapping in it.
	struct trigger : entity::behaviour, collider_holder {
		bool has_bounding_box() const override {
			return collider_holder::has_bounding_box();
		}
		math::aabb get_bounding_box() const override {
			return collider_holder::get_bounding_box();
		}

		using params_t = data::wrapper_params<std::list<collider>>;
		static std::shared_ptr<trigger> create_from_params(const params_t& pms, data::serializer&) {
			auto res = std::make_shared<trigger>();
			for (auto& x : pms) res->add_collider(std::move(x));
			return res;
		}

		// Fired continuously for each object touching our colliders.
		event::subscribable<trigger_event> touched() {
			return events;
		}

		// Return all collidables in the world which are intersecting with us. Updated once
		// per tick.
		auto get_intersecting_collidables() const {
			return util::subrange(in_collision.begin(), in_collision.end());
		}

		// Are there any collidables in get_intersecting_collidables?
		bool has_intersection() const {
			return !in_collision.empty();
		}
	protected:
		void tick() override;

	private:
		event::source<trigger_event> events;
		std::set<collidable *> in_collision;
	};
};
