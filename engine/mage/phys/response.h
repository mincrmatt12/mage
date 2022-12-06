#pragma once

#include "mage/collide/collidable.h"

namespace mage::phys {
	enum struct response_type {
		Ignore, // The collision should be ignored.
		Reacted,  // The collision has been responded to, but no new velocity has been assigned. The new_velocity_vector should be respected for only this 
				  // tick of computation, but it should not persist (useful for sliding/holding in place)
		ReactedWithNewVelocity // The collision has been responded to, and the new_velocity_vector should be used as the entity's velocity following the collision (
							   // useful for bouncing)
	};

	struct collision_response {
		// Respond is called _after_ the moving_object has been advanced to the new location and is allowed to modify the moving object (although touching its position is likely to bork
		// things)
		virtual response_type respond(collide::collidable& moving_object, collide::collidable& hit_object, const math::vec2& old_velocity_vec, math::vec2& new_velocity_vector, const math::vec2& normal) = 0;
	};

	struct stop_response : collision_response {};
	struct halt_response : collision_response {};
	struct slide_response : collision_response {};
	struct bounce_response : collision_response {};
	struct filter_response : collision_response {};
	struct event_response : collision_response {};
}
