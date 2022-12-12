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
		
		bool supports_mouse() override {return true;}
		math::vec2 mouse_pos() override { return {(double)m_mouse_pos.x, (double)m_mouse_pos.y}; }
		input_state mouse_button(m_button button) override {
			switch (button) {
				case M_LEFT: return m_left;
				case M_MIDDLE: return m_mid;
				case M_RIGHT: return m_right;
			}
		}

		bool wants_to_exit() override {return wants_exit;}
		double delta_t_seconds() override {
			return delta_t_last;
		}

	private:
		std::unique_ptr<terminal_canvas> active_canvas;
		std::map<k_key, key_event> keystates;
		
		math::ivec2 m_mouse_pos;
		input_state m_left = input_state::Unpressed, 
					m_mid = input_state::Unpressed,
					m_right = input_state::Unpressed;

		bool wants_exit = false;
		double delta_t_last{};

		uint64_t millis();

		uint64_t last_millis = 0;
	};
};
