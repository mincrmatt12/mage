#pragma once

#include "types.h"
#include "handler.h"

#include <map>
#include <set>
#include <typeindex>
#include <memory>

namespace mage::event {
	struct event_queue {
		// Allocate an event source token ID
		size_t allocate_source_token() {return ++source_id_counter;}
		// Allocate an event handler token ID
		size_t allocate_handler_token() {return ++handler_id_counter;}

		std::set<handler_ref>& get_handlers_for(const token_pair& source) {return source_handler_lists[source];}
		std::set<size_t>& get_sources_for(const token_pair& handler) {return handler_source_lists[handler];}

		bool has_handlers(const token_pair& source) const {return source_handler_lists.contains(source);}
		bool has_sources(const token_pair& handler) const {return handler_source_lists.contains(handler);}

		subscription enregister(const token_pair& source, const token_pair& handler, void * handler_address);

		void free_handler(size_t token);
		void free_source(size_t token);
		void free_handler(const token_pair& t);
		void free_source(const token_pair& t);

		// Ensure the given handler is kept around until the last source it is subscribed to goes out of scope.
		void reference_free_handler(const std::shared_ptr<handler_base> &fh);
		// Remove the internal reference to the free floating handler with the given token ID.
		void unreference_free_handler(size_t id);

		// Return a shared pointer which will keep the given handler in scope (and thus iterators to it valid).
		std::shared_ptr<handler_base> lock_handler(size_t id);

		// Unregister a specific source-->handler subscription.
		void unregister(const subscription& subscription_record);
	private:
		size_t source_id_counter{};
		size_t handler_id_counter{};

		void cleanup_handler(const token_pair &id);

		std::map<token_pair, std::set<handler_ref>, std::less<>> source_handler_lists;
		std::map<token_pair, std::set<size_t>, std::less<>> handler_source_lists;

		std::map<size_t, std::shared_ptr<handler_base>> free_handlers;
	};

	extern event_queue global_event_queue;
}
