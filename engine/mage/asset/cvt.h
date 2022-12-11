#pragma once

#include "mage/asset/blob.h"
#include "mage/data/external.h"
#include "mage/data/serializer.h"

namespace mage::asset {
	struct raw_asset_provider {
		virtual ~raw_asset_provider() {};

		virtual const std::type_info& get_type() = 0;
		virtual std::shared_ptr<const void> load_from(blob& from) = 0;
	};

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

	data::value_t load_from_blob(blob& blb);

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

	template<typename T>
	using single_deserializer = basic_single_deserializer<T, T>;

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

	template<typename T>
	using raw_deserializer = basic_raw_deserializer<T, T>;
}
