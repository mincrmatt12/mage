#pragma once

#include "terminal.h"
#include "mage/ui/environment.h"

namespace mage::ui {
	template<typename Main>
	void run_with_terminal_cfg(Main&& func) {
		terminal t;

		global_environment_cfg.screen = &t;
		global_environment_cfg.timebase = &t;
		global_environment_cfg.input = &t;

		// ENGINE GLOBAL INIT
		func();
	}
}
