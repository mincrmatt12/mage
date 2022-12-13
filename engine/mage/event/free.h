#pragma once

#include <memory>
#include <functional>
#include "handler.h"
#include "mage/event/queue.h"

namespace mage::event {
	// Wraps a callable as a handler for an event.
	template<typename Event>
	struct function_wrapper_handler : handler<Event> {
		template<typename Func>
		function_wrapper_handler(Func&& f) : func(std::forward<Func>(f)) {}

		void on(const Event& e) override {
			func(e);
		}

	private:
		std::function<void(const Event&)> func;
	};

	// Return a function wrapped as a function_wrapper_handler, registerd with the global event queue as a free handler.
	//
	// NOTE: if you do not subscribe it to any source you _must_ call global_event_queue.unreference_free_handler to avoid keeping
	// it around until the program ends.
	template<typename Event, typename Func>
	[[nodiscard]] auto make_free_handler(Func&& f) {
		auto res = std::make_shared<function_wrapper_handler<Event>>(std::forward<Func>(f));
		global_event_queue.reference_free_handler(std::static_pointer_cast<handler_base>(res));
		return res;
	}
	
	// Return a function wrapped as an event handler that will unregister itself after it is called. The same
	// caveats apply to the returned value as do to make_free_handler regarding leaks with free handlers.
	template<typename Event, typename Func>
	[[nodiscard]] auto make_one_time_handler(Func&& f) {
		struct one_time_wrapper_handler : function_wrapper_handler<Event> {
			using function_wrapper_handler<Event>::function_wrapper_handler;

			void on(const Event& e) override {
				function_wrapper_handler<Event>::on(e);
				global_event_queue.unreference_free_handler(this->token);
			}
		};

		auto res = std::make_shared<one_time_wrapper_handler>(std::forward<Func>(f));
		global_event_queue.reference_free_handler(std::static_pointer_cast<handler_base>(res));
		return res;
	}
}
