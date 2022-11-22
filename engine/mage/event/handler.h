#pragma once

#include "event.h"
#include "holder.h"

namespace mage::event {
	template<event Event>
	struct handler {
	};

	template<typename Event, typename Index>
		requires indexed_event_by<Event, Index>
	struct indexed_handler : handler<Event> {
	};
}
