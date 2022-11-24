#pragma once

#include "event.h"
#include "holder.h"

#include <set>

namespace mage::event {
	struct handler_base {
		virtual ~handler_base() {};

		void register_with(handler_holder *src);
		void unregister_with(handler_holder *src);
		bool is_disabled() const {return disabled;}

	protected:
		virtual void on_register_source(handler_holder *src) {};
		virtual void on_unregister_source(handler_holder *src) {};

		std::set<handler_holder *> sources;

		void set_disabled(bool disabled);

		handler_base& operator=(const handler_base&) = default;
		handler_base& operator=(handler_base&&) = default;

	private:
		bool disabled = false;
	};

	template<event Event>
	struct handler : handler_base {
		virtual void handle(const Event& event) = 0;
	};

	template<indexed_event Event>
	struct indexed_handler : handler<Event> {
		const typename Event::index_type index;
	};
}
