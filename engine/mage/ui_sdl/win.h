#pragma once

#include <mage/ui/environment.h>
#include "font.h"
#include "wrappers.h"

namespace mage::ui {
	struct window_backend : screen_backend, input_backend, timebase_backend {
		window_backend(int desired_width, int desired_height, bitmap_font *fnt);

		void loop() override;

		input_state key_state(int keycode) override {return input_state::Unpressed;}

		draw::canvas & begin_frame() override;
		void end_frame() override;

	private:
		std::unique_ptr<draw::memory_backed_canvas> canvas;
		sdl::surf_ptr fnt_tex;
		bitmap_font *fnt;
		sdl::win_ptr window;

		uint32_t sdl_ticker = 0;
	};
}
