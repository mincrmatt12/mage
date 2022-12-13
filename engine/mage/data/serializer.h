#pragma once

#include "mage/data/external.h"
#include "node.h"
#include <unordered_map>
#include <list>

// Main "first-class" serialization interface: used for creating key/value trees of arbitrary collections of objects of arbitrary types.

namespace mage::data {
	class serializer;

	// Types of inter-object references allowed by the serialization system.
	enum struct ref_policy {
		Weak, // Deserializes as a weak_ptr
		Shared, // Deserializes as a shared_ptr
		Unique // Deserialized as a shared_ptr, but ensures only one ref_t will have/get that value.
	};

	// All parameter objects must inherit from this type (used solely for its virtual destructor; the param objects themselves
	// are otherwise opaque outside of their declaring class).
	struct params_base {
		virtual ~params_base() {};
	};

	// Simple empty parameter type
	struct empty_params : params_base {};

	// Wrapper around another serializable type to use as params
	template<typename T>
	struct wrapper_params : T, params_base {
		using T::T;

		friend void from_value_t(wrapper_params<T>& out, const data::value_t& dv, data::serializer& s) {
			from_value_t(static_cast<T&>(out), dv, s);
		}
		friend data::value_t to_value_t(const wrapper_params<T>& in, data::serializer& s) {
			return to_value_t(static_cast<const T&>(in), s);
		}
	};

	template<typename T>
		requires (!std::is_class_v<T>)
	struct wrapper_params<T> : params_base {
		T data;

		friend void from_value_t(wrapper_params<T>& out, const data::value_t& dv, data::serializer& s) {
			from_value_t(out.data, dv, s);
		}
		friend data::value_t to_value_t(const wrapper_params<T>& in, data::serializer& s) {
			return to_value_t(in.data, s);
		}
	};

	// An inter-object reference. from/to_value_t with this type will setup inter-object references to other generic objects.
	// These have one of two states:
	//    - to-be-saved: an existing object has been placed into this object (by shared ptr) and will be serialized at some point
	//      as referenced by another object
	//    - to-be-loaded: a ref_t from the value system has been copied from a key/value tree and will be resolved into an
	//      actual object during construction.
	//
	// During obj->serialize(), the to-be-saved versions are constructed and during obj::create_from_params the to-be-loaded versions
	// are sent to serializer.resolve_reference to get the underlying objects.
	template<typename Base, ref_policy RP>
	struct ref {
		friend ::mage::data::serializer;

		using referred_base = Base;
		constexpr inline static ref_policy policy = RP;
		
		// Construct an empty reference.
		ref() {};
		ref(const std::shared_ptr<Base>& base) : tosave(base) {} // Construct a to-be-saved reference from a shared_ptr
		ref(const std::weak_ptr<Base>& base) : tosave(base.lock()) {} // Construct a to-be-saved reference from a weak_ptr. Locks the weak_ptr
																	  // to ensure the thing to be saved doesn't get destroyed.
		ref(ref_t existing_ref)         : loaded(existing_ref) {} // Construct a to-be-loaded reference from a ref_t.
		ref(extern_ref_t extern_ref)    : eloaded(extern_ref) {} // Construct a to-be-acquired ref from an extern_ref_t.

		// ref objects are truthy when they are non-empty.
		explicit operator bool() const {
			return tosave || loaded.key || !eloaded.key.empty();
		}

		bool is_loaded() const {
			return loaded.key || !eloaded.key.empty();
		}

	private:
		std::shared_ptr<Base> tosave{};
		// Index of loaded-from reference.
		ref_t loaded{};
		extern_ref_t eloaded{};
	};

	template<typename T>
	using shared_ref = ref<T, ref_policy::Shared>;
	template<typename T>
	using weak_ref = ref<T, ref_policy::Weak>;
	template<typename T>
	using unique_ref = ref<T, ref_policy::Unique>;

	struct schema_base;

	// A serializer saves/loads a collection of heterogeneous objects into a collection_node using their
	// schemas as defined with the serializable interface.
	class serializer {
		struct record {
			std::unique_ptr<params_base> params;  // Parameter blob created from object / from_valued 
			std::shared_ptr<void> loaded;         // Loaded object
			std::unique_ptr<value_t> saved;       // Saved value_t to be placed in global list.
			const schema_base *resolved_schema{}; // Resolved schema ptr
			size_t use_count{}; // How many times has this object been referred to (used to check uniqueness)
			bool unique_flag{}; // Has this object been used by a unique ref (used to ensure it stays unique)

			// Given some type info `ti`, find the appropriate address for the loaded-object's base subobject of
			// type `ti`, or throw if that is not a valid base type.
			void * get_adjusted_pointer_for(const std::type_info& ti);
			// Return true if the schema determined for this record's object inherits from or is equal to the given
			// type info.
			bool   holds_pointer_of(const std::type_info& ti);

			void reset_loaded() {
				unique_flag = false;
				use_count = 0;
				loaded.reset();
			}
		};

		// Mapping of reference key number to data about the object it names.
		std::unordered_map<size_t, record> records;
		// Mapping of address to reference key. This might have multiple entries for the same reference key
		// to account for types with multiple bases.
		std::unordered_map<uintptr_t, size_t> address_aliases;
		// Simple linked list that keeps track of what order things were read/should be saved in to preserve
		// topological sorting (in practice so that objects are constructed strictly after all of the things they
		// refer to are).
		std::list<size_t> file_order;

		external_resolver *external_source;

		// Create a shared_ptr to the loaded object for the given record safely casted to the type Base.
		template<typename Base>
		std::shared_ptr<Base> get_adjusted_loaded_pointer(record& rec) {
			return std::shared_ptr<Base>(rec.loaded, reinterpret_cast<Base *>(rec.get_adjusted_pointer_for(typeid(Base))));
		}

		// Allocate a new reference ID and record for the given object at `most_derived_address` which is of serializable
		// type `ti`.
		//
		// If set_unique is true, mark the record's unique_flag.
		size_t register_new_object(const void * most_derived_address, const std::type_info& ti, bool set_unique=false);
		
		// Load an object into a record.
		void load_typed_object_into(const object_node &on, record& record);
		// Given an object_node, dynamically load the parameters/schema for the object it contains.
		void load_typed_object(const object_node &on);
		// Create the object for a given record.
		void instantiate_record(record& rc);
	public:
		serializer(external_resolver* er=default_external_source()) : external_source(er) {}

		// Load a set of heterogeneous objects from a collection of object_nodes. This is the main
		// interface for deserialization.
		void load_from(const collection_node& cn);

		// Load only the parameter objects from the given collection of object_nodes without instantiating any objects.
		void read_parameters_from(const collection_node& cn);
		// Instantiate all the objects loaded from read_parameters_from
		void instantiate_loaded_parameters();
		// Unreference any objects loaded from instantiate_loaded_parameters
		void clear_loaded();

		// Add an arbitrary object to be serialized to the serializer.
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

		// Write all the objects that were passed to add_object, as well as all the objects they referenced into
		// a new collection_node of object_nodes suitable for encoding to disk.
		collection_node write_to();

		// Call a function passing all non-uniquely-owned loaded objects of the given type.
		template<typename Base, typename Func>
		void for_all_loaded(Func&& func) {
			for (auto& [_, rec] : records) {
				if (!rec.holds_pointer_of(typeid(Base))) continue;
				if (rec.unique_flag) continue;
				func(get_adjusted_loaded_pointer<Base>(rec));
			}
		}

		// Return the necessarily single instance loaded of the given type.
		template<typename Base>
		std::shared_ptr<Base> single_loaded() {
			std::shared_ptr<Base> res{};
			for (auto& [_, rec] : records) {
				if (!rec.holds_pointer_of(typeid(Base))) continue;
				if (rec.unique_flag) continue;
				if (res) throw format_error("two or more instances detected in single_loaded");
				res = get_adjusted_loaded_pointer<Base>(rec);
			}
			return res;
		}

		// Clear all internal state (and possibly free any unreferenced loaded objects) to allow this instance
		// to be used for another load/save operation.
		void reset();

		// Given a ref object, return the newly loaded object for it as a shared/weak ptr.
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
			if constexpr (RP != ref_policy::Unique && std::is_const_v<Base>) {
				if (!r.eloaded.key.empty()) {
					if (RP == ref_policy::Unique) throw format_error("cannot have unique reference to external");
					auto res = external_source->resolve_external_reference(typeid(Base), r.eloaded);
					if (!res) throw format_error("failed to find external src " + r.eloaded.key);
					return std::static_pointer_cast<Base>(res);
				}
			}
			else {
				if (!r.eloaded.key.empty()) throw format_error("cannot load external reference into nonconst or unique");
			}
			if (!records.contains(r.loaded.key)) throw format_error("reference used but not defined");
			auto& data = records.at(r.loaded.key);
			if (!data.loaded) throw format_error("reference used but not loaded yet");
			if (RP != ref_policy::Unique && data.unique_flag) throw format_error("cannot get duplicate ref to unique");
			++data.use_count;
			if constexpr (RP == ref_policy::Shared) {
				return get_adjusted_loaded_pointer<Base>(data);
			}
			else if constexpr (RP == ref_policy::Weak) {
				return std::weak_ptr<Base>(get_adjusted_loaded_pointer<Base>(data));
			}
			else {
				if (data.use_count > 1) throw format_error("cannot get unique ref to duplicate");
				data.unique_flag = true;
				return get_adjusted_loaded_pointer<Base>(data); // still returns shared because ownership _is_ shared with
																// the serializer.
			}
		}

		// Given a ref object, register its to-be-saved object with the serializer and return the reference key that was
		// allocated for it.
		template<typename Base, ref_policy RP>
		size_t register_reference(const ref<Base, RP>& r) {
			if (!r) return 0; // 0 == null reference
			if (r.is_loaded()) throw format_error("cannot register already-loaded reference");
			auto address = reinterpret_cast<uintptr_t>(r.tosave.get());
			// If we can already find a record for this object, return it now
			if (address_aliases.contains(address)) {
				// If this is supposed to be a unique reference, and we've already tried to serialize this object, then explode.
				if constexpr (RP == ref_policy::Unique) throw format_error("cannot register duplicate reference for unique");
				size_t f = address_aliases.at(address);
				if (records.at(f).unique_flag) throw format_error("cannot register non-unique ref to unique");
				else ++records.at(f).use_count;
				return f;
			}
			if constexpr (std::is_polymorphic_v<Base>) {
				// Otherwise, we have to find the dynamic schema type and register a lot of stuff.
				return register_new_object(dynamic_cast<const void *>(r.tosave.get()), typeid(*r.tosave), RP == ref_policy::Unique);
			}
			else {
				return register_new_object(static_cast<const void *>(r.tosave.get()), typeid(Base), RP == ref_policy::Unique);
			}
		}
	};

	// to_value_t and from_value_t use ADL to convert an arbitrary type to/from the value_t variant. See also pod.h which
	// contains macros for quickly defining these functions for a basic type.

#define TRIVIAL_TO_FROM_VALUE_T(type) \
	inline value_t to_value_t(type x, serializer&) {return value_t(x);} \
	inline void from_value_t(type& x, const value_t& v, serializer&) { x = std::get<type>(v); }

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
			if (auto x = std::get_if<ref_t>(&v))
				r = ref<Base, RP>(*x); 
			else if (auto x = std::get_if<extern_ref_t>(&v)) {
				r = ref<Base, RP>(*x);
			}
			else throw format_error("wrong type for ref");
		}
		else {
			r = ref<Base, RP>{};
		}
	}

	inline value_t to_value_t(const empty_params& xs, serializer& s) {
		return value_t::new_compound();
	}

	inline void from_value_t(empty_params& x, const value_t& v, serializer&) {}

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

	template<typename X>
	inline value_t to_value_t(const std::list<X>& xs, serializer& s) {
		auto res = value_t::new_array();
		auto& arr = res.as_subnode<collection_node>();
		arr.data.reserve(xs.size());
		for (const auto& x : xs) arr.data.push_back(to_value_t(x, s));
		return res;
	}

	template<typename X>
	inline void from_value_t(std::list<X>& xs, const value_t& v, serializer& s) {
		auto& arr = v.as_subnode<collection_node>();
		xs.clear();
		for (size_t i = 0; i < arr.data.size(); ++i) {
			xs.emplace_back();
			from_value_t(xs.back(), arr.data[i], s);
		}
	}
}
