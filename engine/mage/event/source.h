#pragma once

#include <cstddef>
#include <stdexcept>
#include <typeinfo>
#include "queue.h"
#include "source.h"

namespace mage::event {
	struct source_base {
		source_base() {};
		~source_base();

		source_base(const source_base&) = delete;
		source_base& operator=(const source_base&) = delete;
	protected:
		size_t event_source_token();

		source_base(source_base&& r) :
			p_token(std::exchange(r.p_token, 0)) {}
		source_base& operator=(source_base&& r) {
			if (p_token) global_event_queue.free_source(p_token);
			p_token = std::exchange(r.p_token, 0);
			return *this;
		}
	private:
		size_t p_token{}; // token == 0 indicates unallocated.
	};

	template<typename Event> struct handler;

	template<typename Event>
	struct source : protected virtual source_base {
		using handler_type = handler<Event>;

		subscription register_handler(handler<Event>& handler) {
			return global_event_queue.enregister(get_token_pair(), handler.get_token_pair(), static_cast<void *>(&handler));
		}
		void unregister_handler(handler<Event>& handler) {
			subscription rec = {
				{handler.get_token_pair(), static_cast<void *>(&handler)},
				{get_token_pair()}
			};

			if (global_event_queue.has_sources(rec.handler.handler_id)) {
				// Find us in the handler's subscription list (assuming that it'll probably be smaller)
				for (auto& src : global_event_queue.get_sources_for(rec.handler.handler_id)) {
					if (src.source_id == rec.source.source_id) {
						rec.source.source_reg_pos = src.source_reg_pos;
						rec.handler.handler_reg_pos = rec.source.source_reg_pos->handler_reg_pos;
						global_event_queue.unregister(rec);
						return;
					}
				}
			}

			throw std::invalid_argument("unregistered handler");
		}

		void fire(const Event& e) {
			auto tp = get_token_pair();
			if (!global_event_queue.has_handlers(tp)) return;
			for (auto& rec : global_event_queue.get_handlers_for(get_token_pair())) {
				static_cast<handler<Event> *>(rec.handler_address)->on(e);
			}
		}
	private:
		token_pair get_token_pair() {
			return {event_source_token(), typeid(Event)};
		}
	};

	template<typename ...Events>
	struct multi_source : source<Events>... {};

	template<typename Event>
	struct broadcaster : source<Event>, handler<Event> {
		void on(const Event& e) override {
			fire(e);
		}
	};
}
