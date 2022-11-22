#pragma once

namespace mage::event {
	// Type-generic base event source
	struct event_source_base {};
	struct disable_aware_event_source {};

	template<typename Event>
	struct event_source {

	};

	template<typename Event>
	struct indexed_event_source : event_source<Event> {};
}
