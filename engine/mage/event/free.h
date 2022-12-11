#pragma once

#include <memory>
#include <functional>
#include "handler.h"
#include "mage/event/queue.h"

namespace mage::event {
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

	template<typename Event, typename Func>
	[[nodiscard]] auto make_free_handler(Func&& f) {
		auto res = std::make_shared<function_wrapper_handler<Event>>(std::forward<Func>(f));
		global_event_queue.reference_free_handler(std::static_pointer_cast<handler_base>(res));
		return res;
	}
	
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
