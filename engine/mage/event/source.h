#pragma once

namespace mage::event {
	template<typename Event>
	struct event_source {
		void fire(const Event &evt);
	};

	template<typename Event>
	struct indexed_event_source : event_source<Event> {};
}
