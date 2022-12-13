#pragma once

#include "mage/entity/component.h"
#include <memory>
#include "mage/phys/params.h"
#include "response.h"

namespace mage::phys {
	// Behaviour which moves an entity through a scene respecting colliders.
	struct simulated_motion : entity::behaviour {
		// Collision response implementation, used to determine what to do when a collision occurs.
		std::shared_ptr<collision_response> response;
		// If true, the global gravity term in the scene's physics_params system will be applied.
		bool has_gravity = false;
		// The current velocity of this object in units/s
		math::vec2 velocity;

		struct params_t : data::params_base {
			data::shared_ref<collision_response> response;
			math::vec2 initial_velocity{};
			bool has_gravity{};

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(response),
				POD_OPT_FIELD(initial_velocity),
				POD_OPT_FIELD(has_gravity)
			);
		};

		static std::shared_ptr<simulated_motion> create_from_params(const params_t& pms, data::serializer& s) {
			auto res = std::make_shared<simulated_motion>();
			res->response = s.resolve_reference(pms.response);
			res->velocity = pms.initial_velocity;
			res->has_gravity = pms.has_gravity;
			return res;
		}

		// Returns the actual velocity of the object right now, including the gravity term.
		math::vec2 effective_velocity() const {
			return velocity + accumulated_gravity;
		}

		bool on_ground() const {
			return is_on_ground;
		}

		void add_gravity_impulse(math::vec2 jump) {
			accumulated_gravity += jump;
		}

		void reset_gravity() {
			accumulated_gravity = 0;
		}

	protected:
		math::vec2 accumulated_gravity{};
		bool is_on_ground = false;

		void tick() override;
	};
}
