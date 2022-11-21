#include "format.h"
#include <unordered_map>

namespace mage::data {
	detail::schema_registry& get_schema_registry() {
		static detail::schema_registry registry{};
		return registry;
	}

	namespace detail {
		schema_registry& schema_registry::get_schema_registry() {
			return ::mage::data::get_schema_registry();
		}

		bool schema_registry::is_type_already_registered(const std::type_info& ti) {
			return get_schema_registry().schema_map.contains(&ti);
		}

		void schema_registry::register_new_schema_for(const std::type_info& ti, const char *name, std::unique_ptr<schema_base>&& sb) {
			auto& rg = get_schema_registry();
			rg.name_map[name] = &ti;
			rg.schema_map[&ti] = std::move(sb);
		}
	}

	const schema_base& lookup_schema_for(const std::string& type_name) {
		return lookup_schema_for(*get_schema_registry().name_map.at(type_name));
	}
	const schema_base& lookup_schema_for(const std::type_info& ti) {
		return *get_schema_registry().schema_map.at(&ti);
	}
}
