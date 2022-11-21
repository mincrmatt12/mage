#pragma once

#include "node.h"
#include <unordered_map>
#include <list>

namespace mage::data {
	class serializer;

	enum struct ref_policy {
		Weak,
		Shared
	};

	// Base parameter object, only used for virtual destructor.
	struct params_base {
		virtual ~params_base() {};
	};

	template<typename Base, ref_policy RP>
	struct ref {
		friend ::mage::data::serializer;

		using referred_base = Base;
		constexpr inline static ref_policy policy = RP;
		
		ref() {};
		ref(const std::shared_ptr<Base>& base) : tosave(base) {}
		ref(const std::weak_ptr<Base>& base) : tosave(base.lock()) {}
		ref(ref_t existing_ref)    : loaded(existing_ref) {}

		explicit operator bool() const {
			return tosave || loaded.key;
		}

	private:
		std::shared_ptr<Base> tosave{};
		// Index of loaded-from reference.
		ref_t loaded{};
	};

	template<typename T>
	using shared_ref = ref<T, ref_policy::Shared>;
	template<typename T>
	using weak_ref = ref<T, ref_policy::Weak>;

	struct schema_base;

	class serializer {
		struct record {
			std::unique_ptr<params_base> params; // To-be-saved parameters (not stored for loading)
			std::shared_ptr<void> loaded;        // Loaded object
			std::unique_ptr<value_t> saved;      // Saved value_t to be placed in global list.
			const schema_base *resolved_schema{};// Resolved schema ptr

			// Calls resolved_schema->get_base_address and converts the result.
			void * get_adjusted_pointer_for(const std::type_info& ti);
			bool   holds_pointer_of(const std::type_info& ti);
		};

		std::unordered_map<size_t, record> records;
		std::unordered_map<uintptr_t, size_t> address_aliases;
		std::list<size_t> file_order;

		template<typename Base>
		std::shared_ptr<Base> get_adjusted_loaded_pointer(record& rec) {
			return std::shared_ptr<Base>(rec.loaded, reinterpret_cast<Base *>(rec.get_adjusted_pointer_for(typeid(Base))));
		}

		size_t register_new_object(const void * most_derived_address, const std::type_info& ti);
		void load_typed_object(const object_node &on);

	public:
		void load_from(const collection_node& cn);
		template<typename Base>
		void add_object(Base *b) {
			if (address_aliases.contains(reinterpret_cast<uintptr_t>(b))) return; // already processed
			if constexpr (std::is_polymorphic_v<Base>) {
				register_new_object(dynamic_cast<void *>(b), typeid(*b));
			}
			else {
				register_new_object(static_cast<void *>(b), typeid(Base));
			}
		}
		collection_node write_to();
		template<typename Base, typename Func>
		void for_all_loaded(Func&& func) {
			for (auto& [_, rec] : records) {
				if (!rec.holds_pointer_of(typeid(Base))) continue;
				func(get_adjusted_loaded_pointer<Base>(rec));
			}
		}

		template<typename Base, ref_policy RP>
		auto resolve_reference(const ref<Base, RP>& r) {
			if (!r) {
				// Return empty
				if constexpr (RP == ref_policy::Weak) {
					return std::weak_ptr<Base>{};
				}
				else {
					return std::shared_ptr<Base>{};
				}
			}
			if (r.tosave) throw format_error("cannot resolve to-be-saved reference");
			if (!records.contains(r.loaded.key)) throw format_error("reference used but not defined");
			auto& data = records.at(r.loaded.key);
			if (!data.loaded) throw format_error("reference used but not loaded yet");
			if constexpr (RP == ref_policy::Shared) {
				return get_adjusted_loaded_pointer<Base>(data);
			}
			else if constexpr (RP == ref_policy::Weak) {
				return std::weak_ptr<Base>(get_adjusted_loaded_pointer<Base>(data));
			}
		}

		template<typename Base, ref_policy RP>
		size_t register_reference(const ref<Base, RP>& r) {
			if (!r) return 0; // 0 == null reference
			if (r.loaded.key) throw format_error("cannot register already-loaded reference");
			auto address = reinterpret_cast<uintptr_t>(r.tosave.get());
			// If we can already find a record for this object, return it now
			if (address_aliases.contains(address)) return address_aliases.at(address);
			if constexpr (std::is_polymorphic_v<Base>) {
				// Otherwise, we have to find the dynamic schema type and register a lot of stuff.
				return register_new_object(dynamic_cast<void *>(r.tosave.get()), typeid(*r.tosave));
			}
			else {
				return register_new_object(static_cast<void *>(r.tosave.get()), typeid(Base));
			}
		}
	};

	// Default implementations of `to_value_t` and `from_value_t`; normally resolved via ADL.
#define TRIVIAL_TO_FROM_VALUE_T(type) \
	inline value_t to_value_t(type x, serializer&) {return value_t(x);} \
	inline void from_value_t(type& x, const value_t& v, serializer&) { x = std::get<type>(v); }

	TRIVIAL_TO_FROM_VALUE_T(int64_t);
	TRIVIAL_TO_FROM_VALUE_T(double);
	TRIVIAL_TO_FROM_VALUE_T(bool);
	TRIVIAL_TO_FROM_VALUE_T(std::monostate);

#undef TRIVIAL_TO_FROM_VALUE_T

	inline value_t to_value_t(const std::string& x, serializer&) {return value_t(x);}
	inline void from_value_t(std::string& x, const value_t& v, serializer&) { x = std::get<std::string>(v); }

	// Integral/floating point types
	inline value_t to_value_t(std::integral auto x, serializer&) {return value_t((int64_t)x);}
	inline value_t to_value_t(std::floating_point auto x, serializer&) {return value_t((double)x);}
	template<std::integral T>
	inline void from_value_t(T& x, const value_t& v, serializer&) { x = v.as_number<T>(); }
	template<std::floating_point T>
	inline void from_value_t(T& x, const value_t& v, serializer&) { x = v.as_number<T>(); }

	template<typename Base, ref_policy RP>
	inline value_t to_value_t(const ref<Base, RP>& r, serializer& s) {return r ? value_t(ref_t{s.register_reference(r)}) : value_t{};}
	template<typename Base, ref_policy RP>
	inline void from_value_t(ref<Base, RP>& r, const value_t& v, serializer& s) { 
		if (v) {
			r = ref<Base, RP>(std::get<ref_t>(v)); 
		}
		else {
			r = ref<Base, RP>{};
		}
	}

	// Vectors
	template<typename X>
	inline value_t to_value_t(const std::vector<X>& xs, serializer& s) {
		auto res = value_t::new_array();
		auto& arr = res.as_subnode<collection_node>();
		arr.data.reserve(xs.size());
		for (const auto& x : xs) arr.data.push_back(to_value_t(x, s));
		return res;
	}

	template<typename X>
	inline void from_value_t(std::vector<X>& xs, const value_t& v, serializer& s) {
		auto& arr = v.as_subnode<collection_node>();
		xs.resize(arr.data.size());
		for (size_t i = 0; i < arr.data.size(); ++i) {
			from_value_t(xs[i], arr.data[i], s);
		}
	}
}
