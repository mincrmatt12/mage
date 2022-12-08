#pragma once

#include <cstddef>
#include <optional>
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

		size_t event_source_token();

	protected:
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

	struct empty_event {};

	template<typename Event> struct handler;
	template<typename Event> struct subscribable;

	template<typename ...Events>
	struct source : private source_base {
		template<typename Event>
			requires (std::is_same_v<Event, Events> || ...)
		void fire(const Event& e) {
			token_pair tp = {event_source_token(), typeid(Event)};
			if (!global_event_queue.has_handlers(tp)) return;
			std::shared_ptr<handler_base> lock; // We use this slightly unorthodox variable declaration location to avoid deallocating the handler while we still have an iterator to
												// it.
			for (auto& rec : global_event_queue.get_handlers_for(tp)) {
				lock = global_event_queue.lock_handler( rec.handler_id.first);
				static_cast<handler<Event> *>(rec.handler_address) ->on(e);
			}
		}

		template<typename Event>
			requires (std::is_same_v<Event, Events> || ...)
		operator subscribable<Event>() {
			return {this};
		}

		template<typename Event>
		subscription register_handler(handler<Event>& handler) {
			return *subscribable<Event>(*this).register_handler(handler);
		}

		template<typename Event>
		void unregister_handler(handler<Event>& handler) {
			subscribable<Event>(*this).unregister_handler(handler);
		}
	};

	template<typename Event>
	struct broadcaster : source<Event>, handler<Event> {
		void on(const Event& e) override {
			fire(e);
		}
	};

	template<typename Event>
	struct subscribable {
		subscribable() {}
		subscribable(source_base *s) : src(s) {}

		std::optional<subscription> register_handler(handler<Event>& handler) {
			if (!src) return {};
			return global_event_queue.enregister({src->event_source_token(), typeid(Event)}, handler.get_token_pair(), static_cast<void *>(&handler));
		}

		void unregister_handler(handler<Event>& handler) {
			if (!src) return;
			subscription rec = {
				{handler.get_token_pair(), static_cast<void *>(&handler)},
				{{src->event_source_token(), typeid(Event)}}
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
	private:
		source_base * const src{};
	};
}

// any use of fire() will need the handler template to get expanded
#include "handler.h"
