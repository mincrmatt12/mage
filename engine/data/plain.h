#include "node.h"

#include <iostream>

namespace mage::data {
	value_t read_from_text(std::istream& is);
	void  write_to_text(const value_t& vt, std::ostream& os);
}
