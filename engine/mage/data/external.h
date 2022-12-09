#pragma once

#include "mage/data/node.h"
#include <memory>
#include <typeinfo>

namespace mage::data {
	// Base type for resolving external references in loaded documents. In general, user applications can point this at the asset subsystem.
	//
	// Note that external references only really have meaning for loaded data -- they're entirely resolved and will be regurgitated into
	// any saved data.
	struct external_resolver {
		virtual std::shared_ptr<const void> resolve_external_reference(const std::type_info& desired_type, const extern_ref_t& ert) {
			return {}; // by default, handles nothing
		}
	};

	// This is implemented as a global function returning reference to static variable to avoid initialization order problems.
	external_resolver*& default_external_source();
};
