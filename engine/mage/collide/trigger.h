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
	protected:
		void tick() override;

	private:
		event::source<trigger_event> events;
	};
};
