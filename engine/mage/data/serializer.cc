#include "serializer.h"
#include "format.h"
#include <unordered_set>
#include <deque>

namespace mage::data {
	void * serializer::record::get_adjusted_pointer_for(const std::type_info& ti) {
		return reinterpret_cast<void *>(resolved_schema->get_base_address(loaded.get(), ti));
	}

	bool serializer::record::holds_pointer_of(const std::type_info &ti) {
		return resolved_schema->is_in_registry(ti);
	}

	size_t serializer::register_new_object(const void * mda, const std::type_info& ti, bool set_unique) {
		size_t idx = records.size() + 1; // Record indices start at 1 as 0 is used for null reference.
		file_order.push_front(idx); // When registering an object, place at the start of the file so as to maintain topological ordering.
		records[idx].resolved_schema = &lookup_schema_for(ti);
		records[idx].params = records[idx].resolved_schema->create_params(mda, *this);
		records[idx].use_count = 1;
		records[idx].unique_flag = set_unique;

		// Record all of the possible addresses that could be used to refer to this particular instance.

		address_aliases[reinterpret_cast<uintptr_t>(mda)] = idx;
		for (size_t i = 0; i < records[idx].resolved_schema->number_of_bases(); ++i) {
			address_aliases[records[idx].resolved_schema->get_base_address(mda, records[idx].resolved_schema->get_base_type(i))] = idx;
		}

		return idx;
	}

    void serializer::load_typed_object_into(const object_node& on, record& record) {
        try {
            // First, find the object type
            record.resolved_schema = &lookup_schema_for(on.type_name);
            // Next, resolve the parameters
            record.params = record.resolved_schema->load_params(on.data, *this);
        }
        catch (const format_error& e) {
            throw format_error(std::string("error loading object #") + std::to_string(on.key) + ": " + e.what());
        }
    }

	void serializer::load_typed_object(const object_node& on) {
        if (records.contains(on.key)) throw format_error("duplicate object #" + std::to_string(on.key));
		file_order.push_back(on.key);
		auto& record = records[on.key];
        load_typed_object_into(on, record);
	}

	void serializer::reset() {
		records.clear();
		address_aliases.clear();
		file_order.clear();
	}

    void serializer::instantiate_record(record& rc) {
        rc.loaded = rc.resolved_schema->resolve_object(rc.params.get(), *this);
    }

    void serializer::read_parameters_from(const collection_node &cn) {
		for (const auto& on : cn.data) {
			if (auto p = std::get_if<std::unique_ptr<object_node>>(&on); p) {
				load_typed_object(**p);
			}
			else throw format_error("serializer tried to load non object node type");
		}
    }

    void serializer::instantiate_loaded_parameters() {
		for (size_t idx : file_order) {
            try {
                instantiate_record(records[idx]);
            }
            catch (const format_error& e) {
                throw format_error("error resolving object #" + std::to_string(idx) + ": " + e.what());
            }
		}
    }

	void serializer::load_from(const collection_node& cn) {
        read_parameters_from(cn);
        instantiate_loaded_parameters();
	}

    void serializer::clear_loaded() {
        for (auto& [_, r] : records) {
            r.reset_loaded();
        }
    }

	collection_node serializer::write_to() {
		collection_node res;

		std::unordered_set<size_t> processed_records{};

		// store_params is the actual point at which sub-objects (by reference) are injected into this class, so we take quite a bit of care to
		// allow records to get modified during this iteration. We work by maintaining which records have actually been processed and looping
		// until no new records are added, processing all new ones at each step.

		while (processed_records.size() != records.size()) {
			std::vector<size_t> to_process{};
			for (const auto& [k, _] : records) {
				if (processed_records.contains(k)) continue;
				to_process.push_back(k);
			}
			for (const auto& k : to_process) {
				processed_records.insert(k);
				auto& record = records.at(k);
				record.saved = std::make_unique<value_t>(record.resolved_schema->store_params(record.params.get(), *this));
			}
		}
		
		// Once everything is serialized, place it all into the file in the right order.

		for (size_t idx : file_order) {
			auto on = value_t::new_object();
			auto& obj = on.as_subnode<object_node>();
			auto& record = records.at(idx);
			obj.type_name = record.resolved_schema->name;
			obj.key = idx;
			obj.data = std::move(*record.saved);
			res.data.emplace_back(std::move(on));
		}

		return res;
	}
}
