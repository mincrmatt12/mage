#pragma once

#include <cstdint>

namespace mage::ui {
	enum struct input_state : uint8_t {
		Unpressed, // Button is not being held
		Pressed,   // Button was just presssed
		Held,      // Button is being held
		Released   // Button was just released
	};

	constexpr inline bool is_held(input_state i) {
		return i == input_state::Pressed || i == input_state::Held;
	}

	constexpr input_state evolve(input_state i) {
		switch (i) {
			default: return i;
			case input_state::Pressed: return input_state::Held;
			case input_state::Released: return input_state::Unpressed;
		}
	}
}
