#pragma once

#include "event.h"
#include "holder.h"

#include <set>

namespace mage::event {
	template<event Event>
	struct handler {
		virtual ~handler() {};

		virtual void handle(const Event& event) = 0;
		void add_source(handler_holder *src);
		void remove_source(handler_holder *src);
		bool is_disabled() const {return disabled;}

	protected:
		virtual void on_add_source(handler_holder *src) {};
		virtual void on_remove_source(handler_holder *src) {};

		std::set<handler_holder *> sources;

		void set_disabled(bool disabled);

		handler& operator=(const handler&) = default;
		handler& operator=(handler&&) = default;

	private:
		bool disabled = false;
	};

	template<indexed_event Event>
	struct indexed_handler : handler<Event> {
		const typename Event::index_type index;
	};
}
