#include "node.h"

namespace mage::data {
	value_t value_t::new_object() {
		return value_t(std::make_unique<object_node>());
	}

	value_t value_t::new_compound() {
		return value_t(std::make_unique<node>());
	}

	value_t value_t::new_array() {
		return value_t(std::make_unique<collection_node>());
	}
}
