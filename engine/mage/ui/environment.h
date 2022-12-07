#pragma once

#include "mage/draw/canvas.h"

namespace mage::ui {
	enum struct input_state : uint8_t {
		Unpressed,
		Pressed,
		Held,
		Released
	};

	constexpr inline bool is_held(input_state i) {
		return i == input_state::Pressed || i == input_state::Held;
	}

	struct screen_backend {
		virtual ~screen_backend() {};

		virtual draw::canvas& begin_frame() = 0;
		virtual void          end_frame() {};

		// Returns the estimated size of a single character as width/height
		virtual double estimate_aspect_ratio() { return 0.5; }
	};

	struct input_backend {
		virtual ~input_backend() {};

		virtual input_state key_state(int keycode) = 0;

		virtual bool supports_key_held() { return false; }
	};

	struct timebase_backend {
		virtual ~timebase_backend() {};

		// Call after drawing frame to screen_backend to do bookkeeping + refresh frame
		virtual void loop() {};
	};

	// The environment_cfg aggregates all the implementations of environment-interaction objects: the screen backend, the keyboard/mouse backend, the sound backend, etc.
	// One of the preconditions for using the engine is initializing this struct (perhaps with the default initializers)
	extern struct environment_cfg {
		screen_backend * screen{};
		input_backend  * input{};
		timebase_backend * timebase{};
	} global_environment_cfg;
};
