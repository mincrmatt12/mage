#pragma once

#include "mage/asset/blob.h"
#include "mage/data/external.h"
#include "mage/data/serializer.h"

namespace mage::asset {
	// Asset providers convert from blobs to objects of an arbitrary type.
	struct raw_asset_provider {
		virtual ~raw_asset_provider() {};

		// What type does this provider return?
		virtual const std::type_info& get_type() = 0;
		// Convert the given object into an instance of get_type()
		virtual std::shared_ptr<const void> load_from(blob& from) = 0;
	};

	// Helper to hide the casting used to type-erase raw_asset_provider
	template<typename Asset>
	struct asset_provider : raw_asset_provider {
		const std::type_info & get_type() override {
			return typeid(Asset);
		}

		std::shared_ptr<const void> load_from(blob &from) override {
			return std::static_pointer_cast<const void>(do_load_from(from));
		}
	protected:
		virtual std::shared_ptr<const Asset> do_load_from(blob& from) = 0;
	};

	// Helper which calls the correct parser from data based on the file format associated with the blob.
	data::value_t load_from_blob(blob& blb);

	// Responds to requests for type Requesting by asking a serializer to load something of type Loading, which naturally should
	// be convertible to Requesting.
	template<typename Requesting, typename Loading>
	struct basic_single_deserializer : asset_provider<Requesting> {
	protected:
		std::shared_ptr<const Requesting> do_load_from(blob& from) override {
			data::serializer sz;
			auto dsz = load_from_blob(from);
			sz.load_from(dsz.as_subnode<data::collection_node>());
			return std::static_pointer_cast<const Requesting>(sz.single_loaded<Loading>());
		}
	};

	// Resolve requests for T by using a serializer with single_loaded
	template<typename T>
	using single_deserializer = basic_single_deserializer<T, T>;

	// Responds to requests for type Requesting by using from_value_t on type Loading.
	template<typename Requesting, typename Loading>
	struct basic_raw_deserializer : asset_provider<Requesting> {
	protected:
		std::shared_ptr<const Requesting> do_load_from(blob& from) override {
			data::serializer sz;
			auto dsz = load_from_blob(from);
			std::shared_ptr<Loading> ldg = std::make_shared<Loading>();
			from_value_t(*ldg, dsz, sz);
			return std::static_pointer_cast<const Requesting>(ldg);
		}
	};

	// Resolve requests for T by using ADL-based deserialization.
	template<typename T>
	using raw_deserializer = basic_raw_deserializer<T, T>;
}
