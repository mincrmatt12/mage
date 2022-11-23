#pragma once

#include <concepts>

// In the MAGE event system, we have the following event hierarchy:
//
// [ BASE EVENT ] ---------> [ CANCELLABLE EVENT ]
//        |                        |
//       \|/                      \|/
// [ INDEXED EVENT ] ------->[INDEX+CANCELLABLE EVENT]
//
// all of which could then be subclassed by actual events.
//
// An indexed event has some Index parameter which can be used as a "early filter" mechanism.

namespace mage::event {
	struct event_base {};

	template<typename Index>
	struct indexed_event_base : event_base {
		using index_type = Index;

		indexed_event_base(const Index& x) : index(x) {}
		const Index index;
	};

	template<typename T>
	concept indexed_event = requires {typename T::index_type;} && std::derived_from<T, indexed_event_base<typename T::index_type>>;

	template<typename T>
	concept event = std::derived_from<T, event_base>;

	struct cancellable {
		bool cancelled() const {
			return p_cancelled;
		}

		void cancel() {
			p_cancelled = true;
		}
	private:
		bool p_cancelled = false;
	};

	template<typename T>
	concept cancellable_event = std::derived_from<T, event_base> && std::derived_from<T, cancellable>;
};
