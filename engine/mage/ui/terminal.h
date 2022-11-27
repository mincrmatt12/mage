#pragma once

#include "mage/ui/environment.h"
#include <mage/draw/canvas.h>

namespace mage::ui {
	struct terminal_canvas : draw::memory_backed_canvas {
		using draw::memory_backed_canvas::memory_backed_canvas;

		void sync_with_curses();
	};

	struct terminal : screen_backend, input_backend, timebase_backend {
		draw::canvas & begin_frame() override;
	private:
		std::unique_ptr<terminal_canvas> active_canvas;
	};
};
