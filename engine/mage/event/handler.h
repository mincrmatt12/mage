#pragma once

#include "types.h"
#include <cstddef>

namespace mage::event {
	struct handler_base {
		virtual ~handler_base();

		handler_base(const handler_base&) = delete;
		handler_base(handler_base&&) = delete;

		handler_base& operator=(const handler_base&) = delete;
		handler_base& operator=(handler_base&&) = delete;

		friend struct event_queue;
	protected:
		handler_base();

		const size_t token{};
	};

	template<typename Event> struct subscribable;
	
	template<typename Event>
	struct handler : virtual handler_base {
		friend subscribable<Event>;

		virtual void on(const Event& e) = 0;
	private:
		token_pair get_token_pair() {
			return {token, typeid(Event)};
		}
	};
}
