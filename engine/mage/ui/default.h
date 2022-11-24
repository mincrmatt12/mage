#pragma once

namespace mage::ui {
	template<typename Main>
	void run_with_default_cfg(Main&& func) {
		// ENGINE GLOBAL INIT
		func();
	}
}
