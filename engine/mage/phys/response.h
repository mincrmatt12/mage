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
		virtual ~collision_response() {}
		// Respond is called _after_ the moving_object has been advanced to the new location and is allowed to modify the moving object (although touching its position is likely to bork
		// things)
		virtual response_type respond(collide::collidable& moving_object, collide::collidable& hit_object, math::vec2& eph_vel_vec, math::vec2& cont_vel_vec, const math::vec2& normal) = 0;
	};

	struct stop_response : collision_response {
		stop_response() {}

		response_type respond(collide::collidable &moving_object, collide::collidable &hit_object, math::vec2 &eph_vel_vec, math::vec2 &cont_vel_vec, const math::vec2 &normal) override {
			eph_vel_vec = 0;
			return response_type::Reacted;
		}
	};
	struct halt_response : collision_response {
		halt_response() {}

		response_type respond(collide::collidable &moving_object, collide::collidable &hit_object, math::vec2 &old_velocity_vec, math::vec2 &new_velocity_vector, const math::vec2 &normal) override {
			new_velocity_vector = 0;
			old_velocity_vec = 0;
			return response_type::ReactedWithNewVelocity;
		}
	};
	struct slide_response : collision_response {
		slide_response() {}

		response_type respond(collide::collidable &moving_object, collide::collidable &hit_object, math::vec2 &eph_vel_vec, math::vec2 &cont_vel_vec, const math::vec2 &normal) override {
			eph_vel_vec = eph_vel_vec - normal * eph_vel_vec.dot(normal);
			return response_type::Reacted;
		}
	};
	struct bounce_response : collision_response {
		bounce_response() {}

		response_type respond(collide::collidable &moving_object, collide::collidable &hit_object, math::vec2 &old_velocity_vec, math::vec2 &new_velocity_vector, const math::vec2 &normal) override {
			new_velocity_vector = new_velocity_vector - 2 * normal * (normal.dot(new_velocity_vector));
			old_velocity_vec = old_velocity_vec - 2 * normal * (normal.dot(old_velocity_vec));
			return response_type::ReactedWithNewVelocity;
		}
	};
	struct event_response : collision_response {};
}
