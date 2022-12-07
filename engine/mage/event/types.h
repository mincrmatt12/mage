#pragma once

#include <map>
#include <list>
#include <typeindex>
#include <stddef.h>

namespace mage::event {
	using token_pair = std::pair<size_t, std::type_index>;

	struct source_ref;

	struct handler_ref {
		token_pair handler_id;
		std::list<source_ref>::iterator handler_reg_pos;
		void * handler_address;

		handler_ref(const token_pair& id, void * addr) :
			handler_id(id), handler_reg_pos{}, handler_address(addr) {}
	};

	struct source_ref {
		token_pair source_id;
		std::list<handler_ref>::iterator source_reg_pos;

		source_ref(const token_pair& id) :
			source_id(id), source_reg_pos{} {}
	};

	// Type erased record of a given source-->handler subscription. Can be used to quickly unsubcribe without
	// walking the entire source/handler list.
	struct subscription {
		handler_ref handler;
		source_ref source;
	};
}
