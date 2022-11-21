#include "node.h"

#include <iostream>

// Plain-text save/load functionality for the value_t key/value datastore.

namespace mage::data {
	// Read a value_t from an istream in the plain-text format.
	value_t read_from_text(std::istream& is);
	// Write an existing value_t to an ostream in the plain-text format. This is in general not designed for small file sizes,
	// and will print with otherwise unnecessary whitespace to make the result easier to read.
	void write_to_text(const value_t& vt, std::ostream& os);
}
