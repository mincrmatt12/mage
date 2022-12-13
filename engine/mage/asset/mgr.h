#pragma once

#include "mage/asset/cvt.h"
#include "mage/asset/pack.h"
#include "mage/data/external.h"
#include <map>
#include <typeindex>
#include <filesystem>

namespace mage::asset {
	struct asset_manager : data::external_resolver {
		// Interface to external resolver
		std::shared_ptr<const void> resolve_external_reference(const std::type_info &desired_type, const data::extern_ref_t &ert) override;

		// Add adapters
		void add_converter(std::unique_ptr<raw_asset_provider> &&rap);

		// Add a filesystem source to the asset manager.
		void add_search_path(const std::filesystem::path& full_path_with_trailing_slash, const std::string& virtual_path, blob::fmt fmt=blob::FmtPlainMAGE);

		// Add a hive source to the asset manager -- function pointer that returns a pack::packed_asset *
		void add_hive(const packed_asset * (*find_asset)(const std::string&));

		// Load the asset with the given type and name.
		template<typename Result>
		std::shared_ptr<const Result> load(const std::string& name) {
			return std::static_pointer_cast<const Result>(resolve_external_reference(typeid(Result), {name}));
		}

		// Search for and find a blob with the given name.
		blob read(const std::string& name);
		static asset_manager& default_instance();

		// Reset the cache of preloaded assets; useful for implementing a "hot reload" functionality.
		void reset_cache() {
			cache.clear();
		}
	private:
		// Mapping of supported converters
		std::map<std::type_index, std::unique_ptr<raw_asset_provider>> providers;

		// Cache of loaded assets
		std::map<std::pair<std::string, std::type_index>, std::shared_ptr<const void>> cache;

		struct fs_record {
			std::filesystem::path disk_path;
			std::string prefix;
			blob::fmt format;
		};

		// Hive sources
		std::vector<const packed_asset * (*)(const std::string&)> hives;

		// Filesystem paths
		std::vector<fs_record> search_paths;
	};
};
