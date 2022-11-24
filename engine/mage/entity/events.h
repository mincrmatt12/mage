#include <mage/event/event.h>

namespace mage::entity::evt {
	struct tick_event : event::event_base {}; // Tick events are empty.
};
