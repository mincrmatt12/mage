#pragma once

#include "mage/ui/environment.h"
#include <mage/draw/canvas.h>

namespace mage::ui {
	struct terminal : screen_backend, input_backend {};

	struct terminal_canvas : draw::canvas {};
};
