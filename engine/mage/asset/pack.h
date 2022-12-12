#pragma once

#include "blob.h"
#include <cstring>

namespace mage::asset {
	// Packed asset record
	struct packed_asset {
		const uint8_t * ptr;
		const size_t len;
		const char * name;
		const blob::fmt ffmt;
	};

	// Group of packed assets
	template<const char * const * root, const packed_asset * ...asset>
	struct hive {
		static const packed_asset * check_asset(const std::string& full_target_name) {
			if (full_target_name.starts_with(*root)) {
				auto fname = full_target_name.substr(strlen(*root));
				const packed_asset * result{};
				(void)(!(strcmp(asset->name, fname.c_str()) || (result = asset, false)) || ...);
				return result;
			}
			return {};
		}
	};

	// Container type
	template<typename ...hives>
	struct hive_container {
		static const packed_asset * find_asset(const std::string& full_target_name) {
			const packed_asset * res{};
			(void)((res = hives::check_asset(full_target_name)) || ...);
			return res;
		}
	};
}
