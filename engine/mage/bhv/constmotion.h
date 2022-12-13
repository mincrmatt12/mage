#pragma once

#include "mage/data/pod.h"
#include "mage/data/serializer.h"
#include "mage/entity/component.h"
namespace mage::bhv {
	enum struct motion_function {
		Sinusoid,
		Linear,
		LinearRepeating,
		LinearLooping
	};

	enum struct motion_direction {
		Position,
		Scale,
		Angle
	};

	struct constant_motion : mage::entity::behaviour {
		struct params_t : data::params_base {
			motion_function func = motion_function::Linear;
			motion_direction direction = motion_direction::Angle;
			math::vec2 min; // Only x axis is used for angle.
			math::vec2 max; // Unused in linear mode.
			bool relative = true;
			double period = 1;

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(func),
				POD_FIELD(direction),
				POD_FIELD(min),
				POD_OPT_FIELD(max),
				POD_OPT_FIELD(relative),
				POD_OPT_FIELD(period)
			);
		} params;

		constant_motion(const params_t& p) : params(p) {}
		static std::shared_ptr<constant_motion> create_from_params(const params_t& p, data::serializer&) {
			return std::make_shared<constant_motion>(p);
		}

	protected:
		void tick() override;
		void on_enable() override;
	private:
		math::vec2 compute();

		math::vec2 last{};
		double start{};
	};

	MAKE_ENUM_LOADER(motion_function,
		ENUM_MEMBER(Sinusoid),
		ENUM_MEMBER(Linear),
		ENUM_MEMBER(LinearRepeating),
		ENUM_MEMBER(LinearLooping)
	);

	MAKE_ENUM_LOADER(motion_direction,
		ENUM_MEMBER(Position),
		ENUM_MEMBER(Scale),
		ENUM_MEMBER(Angle)
	);
}
