#pragma once

#include "mage/phys/response.h"
namespace bouncer {
	// Properties of surfaces that a ball can interact with
	struct ball_interaction_type : mage::entity::component {
		enum kind {
			Normal, // Just teleports
			Death,  // Insta-fail
			Bounce, // Ball bounces
			Bounce2, // Ball bounces, clamping velocity magnitude
			Use,    // Ball dies without teleport
		} type;

		explicit ball_interaction_type(kind k) : type(k) {}
		
		using params_t = mage::data::wrapper_params<kind>;
		static std::shared_ptr<ball_interaction_type> create_from_params(const params_t& x, mage::data::serializer&) {
			return std::make_shared<ball_interaction_type>(x.data);
		}

		static kind lookup_on(const mage::entity::entity& e);
	protected:
		void on_attach() override {};
	};

	MAKE_ENUM_LOADER(ball_interaction_type::kind,
		ENUM_MEMBER(Normal),
		ENUM_MEMBER(Death),
		ENUM_MEMBER(Bounce),
		ENUM_MEMBER(Use),
		ENUM_MEMBER(Bounce2)
	);

	struct tele_collision_response : mage::phys::collision_response {
		using params_t = mage::data::empty_params;
		static std::shared_ptr<tele_collision_response> create_from_params(const params_t&, mage::data::serializer&) {
			return std::make_shared<tele_collision_response>();
		}

		mage::phys::response_type respond(mage::collide::collidable &moving_object, mage::collide::collidable &hit_object, mage::math::vec2 &eph_vel_vec, mage::math::vec2 &cont_vel_vec, const mage::math::vec2 &normal, bool) override;
	private:
		mage::phys::die_response die;
		mage::phys::bounce_response bonc;
	};
}
