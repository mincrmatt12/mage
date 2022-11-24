#pragma once

#include "mage/draw/canvas.h"

namespace mage::ui {
	struct screen_backend {
		virtual ~screen_backend();

		virtual draw::canvas& begin_frame();
		virtual void          end_frame();
	};

	struct input_backend {
		virtual ~input_backend();
	};

	// The environment_cfg aggregates all the implementations of environment-interaction objects: the screen backend, the keyboard/mouse backend, the sound backend, etc.
	// One of the preconditions for using the engine is initializing this struct (perhaps with the default initializers)
	extern struct environment_cfg {
		screen_backend * screen{};
		input_backend  * input{};
	} global_environment_cfg;
};
