#pragma once

#include "mage/collide/collidable.h"

namespace mage::phys {
	enum struct response_type {
		Ignore, // The collision should be ignored. Only valid to return if idempotent == true
		Reacted,  // The collision has been responded to, but no new velocity has been assigned. The new_velocity_vector should be respected for only this 
				  // tick of computation, but it should not persist (useful for sliding/holding in place)
		ReactedWithNewVelocity // The collision has been responded to, and the new_velocity_vector should be used as the entity's velocity following the collision (
							   // useful for bouncing)
	};

	namespace evt {
		struct collided_event {
			collide::collidable& moving;
			collide::collidable& hit;

			math::vec2 normal;
			math::vec2 impact_velocity;
			math::vec2 rebound_velocity;

			response_type chosen_response;
		};
	}

	struct collision_response {
		virtual ~collision_response() {}
		// Respond is called _after_ the moving_object has been advanced to the new location and is allowed to modify the moving object (although touching its position is likely to bork
		// things) This may be called multiple times for a single collision, however the idempotent flag will only be set for one of them.
		virtual response_type respond(collide::collidable& moving_object, collide::collidable& hit_object, math::vec2& eph_vel_vec, math::vec2& cont_vel_vec, const math::vec2& normal, bool idempotent=true) = 0;

		// Pre-respond is _not guaranteed_ to be called, but if so should return whether or not a given collidable _definitely_ won't be interacting. The two objects passed may 
		// not even be in collision.
		//
		// However, this _is_ used by the gravity system, so if you want an object to not affect gravity, you should implement this according to whatever intangibility policy you have.
		virtual bool will_ignore(const collide::collidable& moving_object, const collide::collidable& hit_object) const {return false;}
	};

	struct die_response : collision_response {
		die_response() {}

		using params_t = data::empty_params;
		static std::shared_ptr<die_response> create_from_params(const params_t&, data::serializer&) {
			return std::make_shared<die_response>();
		}

		response_type respond(collide::collidable &moving_object, collide::collidable &hit_object, math::vec2 &eph_vel_vec, math::vec2 &cont_vel_vec, const math::vec2 &normal, bool id) override {
			if (id) moving_object.get_parent_entity()->kill();
			return response_type::Ignore;
		}
	};

	struct stop_response : collision_response {
		stop_response() {}

		using params_t = data::empty_params;
		static std::shared_ptr<stop_response> create_from_params(const params_t&, data::serializer&) {
			return std::make_shared<stop_response>();
		}

		response_type respond(collide::collidable &moving_object, collide::collidable &hit_object, math::vec2 &eph_vel_vec, math::vec2 &cont_vel_vec, const math::vec2 &normal, bool) override {
			eph_vel_vec = 0;
			return response_type::Reacted;
		}
	};
	struct halt_response : collision_response {
		halt_response() {}

		using params_t = data::empty_params;
		static std::shared_ptr<halt_response> create_from_params(const params_t&, data::serializer&) {
			return std::make_shared<halt_response>();
		}

		response_type respond(collide::collidable &moving_object, collide::collidable &hit_object, math::vec2 &old_velocity_vec, math::vec2 &new_velocity_vector, const math::vec2 &normal, bool) override {
			new_velocity_vector = 0;
			old_velocity_vec = 0;
			return response_type::ReactedWithNewVelocity;
		}
	};
	struct slide_response : collision_response {
		slide_response() {}

		using params_t = data::empty_params;
		static std::shared_ptr<slide_response> create_from_params(const params_t&, data::serializer&) {
			return std::make_shared<slide_response>();
		}

		response_type respond(collide::collidable &moving_object, collide::collidable &hit_object, math::vec2 &eph_vel_vec, math::vec2 &cont_vel_vec, const math::vec2 &normal, bool) override {
			eph_vel_vec = eph_vel_vec - normal * eph_vel_vec.dot(normal);
			return response_type::Reacted;
		}
	};
	struct bounce_response : collision_response {
		bounce_response() {}

		using params_t = data::empty_params;
		static std::shared_ptr<bounce_response> create_from_params(const params_t&, data::serializer&) {
			return std::make_shared<bounce_response>();
		}

		response_type respond(collide::collidable &moving_object, collide::collidable &hit_object, math::vec2 &old_velocity_vec, math::vec2 &new_velocity_vector, const math::vec2 &normal, bool) override {
			new_velocity_vector = new_velocity_vector - 2 * normal * (normal.dot(new_velocity_vector));
			old_velocity_vec = old_velocity_vec - 2 * normal * (normal.dot(old_velocity_vec));
			return response_type::ReactedWithNewVelocity;
		}
	};
	struct event_response : collision_response {
		std::shared_ptr<collision_response> base;

		response_type respond(collide::collidable &moving_object, collide::collidable &hit_object, math::vec2 &eph_vel_vec, math::vec2 &cont_vel_vec, const math::vec2 &normal, bool id) override {
			evt::collided_event event {
				.moving = moving_object,
				.hit = hit_object,
				.normal = normal,
				.impact_velocity = cont_vel_vec
			};
			event.chosen_response = base->respond(moving_object, hit_object, eph_vel_vec, cont_vel_vec, normal);
			event.rebound_velocity = cont_vel_vec;
			if (id) events.fire(event);
			return event.chosen_response;
		}

		event::subscribable<evt::collided_event> collided() {
			return events;
		}

		using params_t = mage::data::wrapper_params<mage::data::shared_ref<collision_response>>;
		static std::shared_ptr<event_response> create_from_params(const params_t& p, mage::data::serializer &s) {
			auto res = std::make_shared<event_response>();
			res->base = s.resolve_reference(p);
			return res;
		}
	private:
		event::source<evt::collided_event> events;
	};
}
