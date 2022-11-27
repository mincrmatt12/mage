#pragma once

#include "terminal.h"
#include "environment.h"

namespace mage::ui {
	template<typename Main>
	void run_with_default_cfg(Main&& func) {
		terminal t;

		global_environment_cfg.screen = &t;
		global_environment_cfg.timebase = &t;
		global_environment_cfg.input = &t;

		// ENGINE GLOBAL INIT
		func();
	}
}
