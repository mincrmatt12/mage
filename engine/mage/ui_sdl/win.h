#pragma once

#include <mage/ui/environment.h>
#include "font.h"
#include "wrappers.h"

namespace mage::ui {
	struct window_backend : screen_backend, input_backend, timebase_backend {
		window_backend(int desired_width, int desired_height, bitmap_font *fnt);
		~window_backend();

		void loop() override;

		key_event key_state(k_key) override;
		std::vector<key_event> key_events() override;
		double estimate_aspect_ratio() override;

		bool supports_key_held() override {
			return true;
		}

		draw::canvas & begin_frame() override;
		void end_frame() override;

		bool wants_to_exit() override {
			return wants_exit;
		}

		double tick_hz() override {return 60;}
		double delta_t_seconds() override {return delta_t_last;}

	private:
		std::unique_ptr<draw::memory_backed_canvas> canvas;
		sdl::surf_ptr fnt_tex;
		bitmap_font *fnt;
		sdl::win_ptr window;

		uint32_t sdl_ticker = 0;
		double delta_t_last = 1/60.;
		bool wants_exit = false;

		std::map<k_key, key_event> keystates;
		std::vector<key_event> keyqueue;
	};
}
