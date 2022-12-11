#pragma once

#include "mage/draw/canvas.h"
#include "mage/event/source.h"
#include "kcode.h"
#include "is.h"
#include "mage/ui/mcode.h"

namespace mage::ui {

	struct screen_backend {
		virtual ~screen_backend() {};

		virtual draw::canvas& begin_frame() = 0;
		virtual void          end_frame() {};

		// Returns the estimated size of a single character as width/height
		virtual double estimate_aspect_ratio() { return 0.5; }
	};

	struct input_backend {
		virtual ~input_backend() {};

		virtual key_event key_state(k_key keycode) = 0;
		virtual std::vector<key_event> key_events() = 0;

		virtual bool supports_key_held() { return false; }
		virtual bool wants_to_exit() { return false; }

		virtual bool supports_mouse() { return false; }

		virtual math::vec2 mouse_pos() { return {}; }
		virtual input_state mouse_button(m_button button) { return input_state::Unpressed; }
	};

	struct timebase_backend {
		virtual ~timebase_backend() {};

		// Call after drawing frame to screen_backend to do bookkeeping + refresh frame
		virtual void loop() {};

		// Request the current tickrate
		virtual double tick_hz() {return 20;}

		// Compute the current effective tick per second (or <zero if not supported)
		virtual double delta_t_seconds() {return 1/tick_hz();}
	};

	// The environment_cfg aggregates all the implementations of environment-interaction objects: the screen backend, the keyboard/mouse backend, the sound backend, etc.
	// One of the preconditions for using the engine is initializing this struct (perhaps with the default initializers)
	extern struct environment_cfg {
		screen_backend * screen{};
		input_backend  * input{};
		timebase_backend * timebase{};
	} global_environment_cfg;
};
