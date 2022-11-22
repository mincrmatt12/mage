#pragma once

namespace mage::event {
	// Object which contains reference to an event_handler, and which event_handler can use to deregister itself. If an event handler goes out of scope,
	// it will notify all of its subscribers via this type and similarly if a subscriber goes out of scope it can notify its handler via this type. The
	// handler_holder can also be used to notify sources of enable/disable data early.
	struct handler_holder {
		// Called by handler to tell source it has been disabled/enabled.
		virtual void notify_disabled(bool) {};
		// Called by handler from its destructor to tell source it will no longer exist.
		virtual void notify_destroyed() = 0;
	};
}
