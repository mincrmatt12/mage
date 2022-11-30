#pragma once

#include <map>
#include <list>
#include <typeindex>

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

	struct event_queue {
		size_t allocate_source_token() {return ++source_id_counter;}
		size_t allocate_handler_token() {return ++handler_id_counter;}

		std::list<handler_ref>& get_handlers_for(const token_pair& source) {return source_handler_lists[source];}
		std::list<source_ref>& get_sources_for(const token_pair& handler) {return handler_source_lists[handler];}

		bool has_handlers(const token_pair& source) const {return source_handler_lists.contains(source);}
		bool has_sources(const token_pair& handler) const {return handler_source_lists.contains(handler);}

		subscription enregister(const token_pair& source, const token_pair& handler, void * handler_address);

		void free_handler(size_t token);
		void free_source(size_t token);
		void free_handler(const token_pair& t);
		void free_source(const token_pair& t);

		void unregister(const subscription& subscription_record);
	private:
		size_t source_id_counter{};
		size_t handler_id_counter{};

		std::map<token_pair, std::list<handler_ref>, std::less<>> source_handler_lists;
		std::map<token_pair, std::list<source_ref>, std::less<>> handler_source_lists;
	};

	extern event_queue global_event_queue;
}
