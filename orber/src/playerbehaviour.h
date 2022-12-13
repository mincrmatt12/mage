#include "mage/entity/component.h"
#include <mage/phys/response.h>

namespace orber {
	struct hazard : mage::entity::component {
		// A hazard defines an entity as causing the player pain when they interact with it.
		// Some hazards disappear quickly and inflict cumulative damage to the player (bullet)
		// while some will cause instant death.
		struct params_t : mage::data::params_base {
			bool die_on_impact = false;
			bool instakill = false;
			int hit_points{1};

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_OPT_FIELD(die_on_impact),
				POD_OPT_FIELD(instakill),
				POD_OPT_FIELD(hit_points)
			);
		} params;

		hazard() {}
		hazard(const params_t& x) : params(x) {}

		static std::shared_ptr<hazard> create_from_params(const params_t& pms, mage::data::serializer&) {
			return std::make_shared<hazard>(pms);
		}

		mage::event::subscribable<mage::event::empty_event> caused_hurt() {
			return events;
		}

		// Causes player to get hurt as well.
		void on_hit();
	protected:
		void on_attach() override {};
	private:
		mage::event::source<mage::event::empty_event> events;
	};

	// Decorates any collision response that has hazards, or the player.
	struct hurt_collision_response : mage::phys::collision_response {
		std::shared_ptr<collision_response> base;

		using params_t = mage::data::wrapper_params<mage::data::shared_ref<collision_response>>;
		static std::shared_ptr<hurt_collision_response> create_from_params(const params_t& p, mage::data::serializer &s) {
			auto res = std::make_shared<hurt_collision_response>();
			res->base = s.resolve_reference(p);
			return res;
		}

		mage::phys::response_type respond(mage::collide::collidable &moving_object, mage::collide::collidable &hit_object, mage::math::vec2 &eph_vel_vec, mage::math::vec2 &cont_vel_vec, const mage::math::vec2 &normal, bool id) override;
		
		bool will_ignore(const mage::collide::collidable &moving_object, const mage::collide::collidable &hit_object) const override {
			return base->will_ignore(moving_object, hit_object);
		}
	};
};
