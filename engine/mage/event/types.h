#pragma once

#include <map>
#include <list>
#include <typeindex>
#include <stddef.h>

namespace mage::event {
	// Single handler/source reference, based on the unique ID and event type.
	using token_pair = std::pair<size_t, std::type_index>;

	struct handler_ref {
		token_pair handler_id;
		void * handler_address;

		handler_ref(const token_pair& id, void * addr = {}) :
			handler_id(id), handler_address(addr) {}

		auto operator<=>(const handler_ref& o) const {
			return handler_id <=> o.handler_id;
		}
	};

	// Type erased record of a given source-->handler subscription. Can be used to quickly unsubcribe without
	// walking the entire source/handler list.
	struct subscription {
		token_pair handler;
		token_pair source;
	};
}
