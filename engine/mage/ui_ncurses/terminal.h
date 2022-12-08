#pragma once

#include <mage/ui/environment.h>
#include <mage/draw/canvas.h>
#include <set>

namespace mage::ui {
	struct terminal_canvas : draw::memory_backed_canvas {
		using draw::memory_backed_canvas::memory_backed_canvas;

		void sync_with_curses();
	};

	struct terminal : screen_backend, input_backend, timebase_backend {
		terminal();
		~terminal();

		terminal(const terminal&) = delete;
		terminal(terminal&&) = delete;

		terminal& operator=(const terminal&) = delete;
		terminal& operator=(terminal&&) = delete;

		draw::canvas & begin_frame() override;
		void end_frame() override;

		void loop() override;

		key_event key_state(k_key) override;
		std::vector<key_event> key_events() override;

	private:
		std::unique_ptr<terminal_canvas> active_canvas;
		std::map<k_key, key_event> keystates;
	};
};
