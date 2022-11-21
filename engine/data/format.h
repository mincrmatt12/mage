#pragma once

#include <memory>
#include <concepts>
#include <typeindex>
#include "node.h"
#include "serializer.h"

// Core definitions for the "first-class" serialization system. Contains the interface which all serializable
// types must inherit from, as well as the interface to the registry of all serializable types.

namespace mage::data {
	// Base schema object declaration. Capable of:
	// - loading parameters from a specific data Node + some mechanism to mark references
	// - converting parameters + some mechanism to resolve references into an object
	// - storing an object + some mechanism to store references into a parameter object
	// - converting parameters + preserialized references into a data Node
	// - performing the equivalent of static_cast on arbitrary pointers.
	// - checking implemented bases of types
	struct schema_base {
		virtual ~schema_base() {};
		schema_base(const char * name) : name(name) {};

		// Given some value_t representing the parameters for an object of this schema's type, create
		// the params object blob.
		virtual std::unique_ptr<params_base> load_params(const value_t&, serializer&) const = 0;
		// Given the params object blob created by load_params along with a serializer containing resolved references,
		// create the underlying object.
		virtual std::shared_ptr<void> resolve_object(std::unique_ptr<params_base> params_blob, serializer&) const = 0;

		// Given an existing instance of the object of this schema's type and a serializer to mark references,
		// create the parameter blob.
		virtual std::unique_ptr<params_base> create_params(const void * object, serializer&) const = 0;
		// Given the parameter blob from create_params, construct the serialized value_t for the object.
		virtual value_t store_params(std::unique_ptr<params_base> params_blob, serializer&) const = 0;

		// The pointers returned from resolve_object will be of this type.
		virtual const std::type_info& get_type() const = 0;

		// Number of implemented bases by this schema's type. Used as maximum index for get_base_type.
		virtual size_t number_of_bases() const = 0;
		// Get the n-th base type that this schema's type implements. Use number_of_bases() to query the maximum range.
		virtual const std::type_info& get_base_type(size_t index) const = 0;
		// Given a pointer to an object of this schema's type (presumably constructed via resolve_object but also possibly
		// by dynamic_cast<void *> on an object where typeid of that object found this schema object) and a desired
		// base type, get the address of that base type's corresponding subobject.
		virtual uintptr_t get_base_address(const void * object, const std::type_info& ti) const = 0;

		// Check if the given base type is implemented by this schema's type.
		bool is_in_registry(const std::type_info& x) const {
			if (x == get_type()) return true;
			for (size_t i = 0; i < number_of_bases(); ++i) if (x == get_base_type(i)) return true;
			return false;
		}
		template<typename Environ>
		bool is_in_registry() const { return is_in_registry(typeid(Environ)); }

		// The human-readable and serialized name of this schema's type. Not necessarily related to the actual type name
		// nor to typeid().name().
		const std::string name;
	};

	namespace detail {
		// This concept is satisfied by types which implement all the requirements to subclass serializable (i.e. the params_t typedef
		// and static members). Used to make cleaner error messages.
		template<typename Obj>
		concept implements_serializable_statics = requires {typename Obj::params_t;} && requires(typename Obj::params_t&& params, serializer& s) {
			{Obj::create_from_params(std::move(params), s)} -> std::same_as<std::shared_ptr<Obj>>;
		} && std::derived_from<typename Obj::params_t, params_base> && std::is_default_constructible_v<typename Obj::params_t>;
	}

	template<typename Obj, typename... Bases>
	struct register_serializable;

	// Given the human-readable/serialized name of a type, get the corresponding schema_base interface to it, or throw range_error.
	const schema_base& lookup_schema_for(const std::string& type_name);
	// Given the typeid of a type, get the corresponding schema_base interface to it, or throw range_error.
	const schema_base& lookup_schema_for(const std::type_info& type_id);

	namespace detail {
		// The underlying object which contains the static maps from string/typeid to schema_base. A static instance of this
		// is managed by the get_schema_registry type using the intialization rules for static function variables to avoid
		// order problems.
		class schema_registry {
			// While the type has to be declared in the header for template reasons, we only want a select number of interfaces
			// to actually get direct access to the maps, so friendship is used to permit this.

			template<typename Obj, typename... Bases>
			friend struct ::mage::data::register_serializable;
			friend const schema_base& ::mage::data::lookup_schema_for(const std::string& type_name);
			friend const schema_base& ::mage::data::lookup_schema_for(const std::type_info& type_id);
		private:
			std::unordered_map<std::string, std::type_index> name_map;
			// We hold unique_ptrs in the actual type object to avoid deinitialization ordering problems -- static references
			// to the maps are only used by constructors.
			std::unordered_map<std::type_index, std::unique_ptr<schema_base>> schema_map;

			static schema_registry& get_schema_registry();

			static bool is_type_already_registered(const std::type_info& ti);
			static void register_new_schema_for(const std::type_info& ti, const char *name, std::unique_ptr<schema_base>&& sb);
		};
	}

	// Base interface which anything that wants to be serialized by serializer must inherit from. Uses CRTP, so some type
	// 
	// struct Thing : Interface {};
	//
	// must inherit as
	//
	// struct Thing : Interface, serializable<Thing, Interface> {};
	//
	// as well as provide (in addition to the virtual serialize method):
	//  - a public typedef params_t corresponding to the parameter blob type which should inherit from params_Base
	//  - a static function create_from_params which should convert a parameter blob into a new instance of the object
	//    returned as a shared_ptr to Obj.
	//
	// In order for anything to actually serialize/deserialize as this type, there must also be a static global of 
	// type register_serializable<Obj, Bases...> instantiated in some translation unit. In general this is accomplished simply
	// by 
	//
	// static auto register_my_thing = register_serializable<Thing, Interface>("mygame::Thing");
	template<typename Obj, typename... Bases>
	struct serializable {
		// Given a serializer, construct the parameter blob for this object.
		virtual std::unique_ptr<params_base> serialize(serializer &) const = 0;

	private:
		// Only the registerer object is supposed to be able to obtain the implementation of schema directly.
		friend register_serializable<Obj, Bases...>;

		class schema : public schema_base {
			const std::type_info* const bases[sizeof...(Bases)] = {&typeid(Bases)...};
		public:
			using schema_base::schema_base;

			size_t number_of_bases() const override {
				return sizeof...(Bases);
			}

			const std::type_info & get_base_type(size_t index) const override {
				return *bases[index];
			}

			uintptr_t get_base_address(const void *object, const std::type_info &ti) const override {
				const Obj * the_ptr = reinterpret_cast<const Obj *>(object); // object must by precondition be pointing at Obj
				if (ti == typeid(Obj)) return reinterpret_cast<uintptr_t>(the_ptr); // allow using object as its own type (for nonpolymorphic serializables)
				uintptr_t res = [&]<std::size_t ...p>(std::index_sequence<p...>) -> uintptr_t {
					return (((ti == *bases[p]) ? reinterpret_cast<uintptr_t>(static_cast<const Bases *>(the_ptr)) : 0) + ... + 0);
				}(std::index_sequence_for<Bases...>{}); // This ridiculuous expression iterates over the bases array with a compile-time unrolled
														// loop and selects the correct one. Addition is used because at most one of these
														// should be equal to ti and since we're returning addresses not pointers we can just
														// sum all of the mostly-zero entries to get the correct one.
				if (!res) throw format_error("invalid type_info not in bases"); // If none of the entries matched, the sum will be zero and so
																				// we should throw because the given base isn't supported.
				return res;
			}

			const std::type_info & get_type() const override {
				return typeid(Obj);
			}

			std::unique_ptr<params_base> load_params(const value_t &v, serializer &s) const override {
				// We place this static assert here so that it stops compilation _before_ all the unreadable error messages
				// from things not existing show up. In general it should be moved if other things depending on params_t or create_from_params appear
				// earlier in the file.
				static_assert(detail::implements_serializable_statics<Obj>, "Serializable interface not satisfied; does create_from_params and params_t exist?");
				using ::mage::data::from_value_t; // setup for ADL.
				using params_t = typename Obj::params_t;
				auto res = std::make_unique<params_t>(); // Create a blank instance of the params_t. params_t is required to be default constructible.
				from_value_t(*res, v, s);
				return std::move(res);
			}

			std::shared_ptr<void> resolve_object(std::unique_ptr<params_base> params_blob, serializer &s) const override {
				using params_t = typename Obj::params_t;
				return Obj::create_from_params(static_cast<params_t &&>(std::move(*params_blob)), s); // params_blob was returned from load_params which
																									  // created it as params_t
			}

			std::unique_ptr<params_base> create_params(const void *object, serializer &s) const override {
				const Obj * the_ptr = reinterpret_cast<const Obj *>(object); // object is required by precondition to be pointing directly at Obj.
				return the_ptr->serialize(s);
			}

			value_t store_params(std::unique_ptr<params_base> params_blob, serializer &s) const override {
				using ::mage::data::to_value_t;
				using params_t = typename Obj::params_t;
				return to_value_t(static_cast<const params_t &>(*params_blob), s); // Strictly speaking this cast isn't enforced by precondition but it's
																				   // the implementing type's problem if it returns the wrong type.
			}
		};
	};

	// Useable as 
	//
	// static auto my_component = register_serializable<MYcomponent, Component>("name");
	//
	// to register a given serializable type into the global registry.
	template<typename Obj, typename... Bases>
	struct register_serializable {
		register_serializable(const char *name) {
			if (detail::schema_registry::is_type_already_registered(typeid(Obj))) return;
			detail::schema_registry::register_new_schema_for(typeid(Obj), name, std::move(std::make_unique<typename serializable<Obj, Bases...>::schema>(name)));
		}
	};

	template<typename Obj>
	const schema_base& lookup_schema_for() {
		return lookup_schema_for(typeid(Obj));
	}
};
