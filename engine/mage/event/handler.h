#pragma once

#include "queue.h"
#include <cstddef>

namespace mage::event {
	struct handler_base {
		handler_base();
		~handler_base();

		template<typename Event>
		friend struct handler;

		handler_base(const handler_base&) = delete;
		handler_base(handler_base&&) = delete;

		handler_base& operator=(const handler_base&) = delete;
		handler_base& operator=(handler_base&&) = delete;
	private:
		size_t token{};
	};

	template<typename Event> struct source;
	
	template<typename Event>
	struct handler : protected virtual handler_base {
		using source_type = source<Event>;
		friend source_type;

		virtual void on(const Event& e) = 0;
	private:
		token_pair get_token_pair() {
			return {token, typeid(Event)};
		}
	};
}
