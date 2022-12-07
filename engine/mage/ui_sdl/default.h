#pragma once

#include "win.h"
#include "mage/ui/environment.h"
#include "font_vga816.h"
#include <iostream>

namespace mage::ui {
	template<typename Font=font_vga816, typename Main>
	void run_with_sdl_cfg(int dw, int dh, Main&& func) {
		Font f;
		window_backend wb{dw, dh, &f};

		global_environment_cfg.screen = &wb;
		global_environment_cfg.timebase = &wb;
		global_environment_cfg.input = &wb;

		// ENGINE GLOBAL INIT
		func();
	}
}
