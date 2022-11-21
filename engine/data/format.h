#pragma once

#include <memory>
#include <concepts>
#include <typeindex>
#include "node.h"
#include "serializer.h"

namespace mage::data {
	// Base schema object declaration. Capable of:
	// - loading parameters from a specific data Node + some mechanism to mark references
	// - converting parameters + some mechanism to resolve references into an object
	// - storing an object + some mechanism to store references into a parameter object
	// - converting parameters + preserialized references into a data Node
	struct schema_base {
		virtual ~schema_base() {};
		schema_base(const char * name) : name(name) {};

		virtual std::unique_ptr<params_base> load_params(const value_t&, serializer&) const = 0;
		virtual std::shared_ptr<void> resolve_object(std::unique_ptr<params_base> params_blob, serializer&) const = 0;

		virtual std::unique_ptr<params_base> create_params(const void * object, serializer&) const = 0;
		virtual value_t store_params(std::unique_ptr<params_base> params_blob, serializer&) const = 0;

		// The pointers returned from resolve_object will be of this type.
		virtual const std::type_info& get_type() const = 0;

		virtual size_t number_of_bases() const = 0;
		virtual const std::type_info& get_base_type(size_t index) const = 0;
		// Should throw format_error if ti is not a valid base.
		virtual uintptr_t get_base_address(const void * object, const std::type_info& ti) const = 0;

		// Return a pointer of type void to the base class subobject for the given type info.
		// This only functions properly on pointers returned from resolve_object

		bool is_in_registry(const std::type_info& x) const {
			if (x == get_type()) return true;
			for (size_t i = 0; i < number_of_bases(); ++i) if (x == get_base_type(i)) return true;
			return false;
		}
		template<typename Environ>
		bool is_in_registry() const { return is_in_registry(typeid(Environ)); }

		const std::string name;
	};

	namespace detail {
		template<typename Obj>
		concept implements_serializable_statics = requires {typename Obj::params_t;} && requires(typename Obj::params_t&& params, serializer& s) {
			{Obj::create_from_params(std::move(params), s)} -> std::same_as<std::shared_ptr<Obj>>;
		} && std::derived_from<typename Obj::params_t, params_base>;
	}

	template<typename Obj, typename... Bases>
	struct register_serializable;

	const schema_base& lookup_schema_for(const std::string& type_name);
	const schema_base& lookup_schema_for(const std::type_info& type_id);

	namespace detail {
		class schema_registry {
			template<typename Obj, typename... Bases>
			friend struct ::mage::data::register_serializable;
			friend const schema_base& ::mage::data::lookup_schema_for(const std::string& type_name);
			friend const schema_base& ::mage::data::lookup_schema_for(const std::type_info& type_id);
		private:
			std::unordered_map<std::string, std::type_index> name_map;
			std::unordered_map<std::type_index, std::unique_ptr<schema_base>> schema_map;

			static schema_registry& get_schema_registry();

			static bool is_type_already_registered(const std::type_info& ti);
			static void register_new_schema_for(const std::type_info& ti, const char *name, std::unique_ptr<schema_base>&& sb);
		};
	}

	template<typename Obj, typename... Bases>
	struct serializable {
		virtual std::unique_ptr<params_base> serialize(serializer &) const = 0;

	private:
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
				const Obj * the_ptr = reinterpret_cast<const Obj *>(object);
				if (ti == typeid(Obj)) return reinterpret_cast<uintptr_t>(the_ptr);
				uintptr_t res = [&]<std::size_t ...p>(std::index_sequence<p...>) -> uintptr_t {
					return (((ti == *bases[p]) ? reinterpret_cast<uintptr_t>(static_cast<const Bases *>(the_ptr)) : 0) + ... + 0);
				}(std::index_sequence_for<Bases...>{});
				if (!res) throw format_error("invalid type_info not in bases");
				return res;
			}

			const std::type_info & get_type() const override {
				return typeid(Obj);
			}

			std::unique_ptr<params_base> load_params(const value_t &v, serializer &s) const override {
				static_assert(detail::implements_serializable_statics<Obj>, "Serializable interface not satisfied; does create_from_params and params_t exist?");
				using ::mage::data::from_value_t;
				using params_t = typename Obj::params_t;
				auto res = std::make_unique<params_t>();
				from_value_t(*res, v, s);
				return std::move(res);
			}

			std::shared_ptr<void> resolve_object(std::unique_ptr<params_base> params_blob, serializer &s) const override {
				using params_t = typename Obj::params_t;
				return Obj::create_from_params(static_cast<params_t &&>(std::move(*params_blob)), s);
			}

			std::unique_ptr<params_base> create_params(const void *object, serializer &s) const override {
				const Obj * the_ptr = reinterpret_cast<const Obj *>(object);
				return the_ptr->serialize(s);
			}

			value_t store_params(std::unique_ptr<params_base> params_blob, serializer &s) const override {
				using ::mage::data::to_value_t;
				using params_t = typename Obj::params_t;
				return to_value_t(static_cast<const params_t &>(*params_blob), s);
			}
		};
	};

	// useable as static auto my_component = register_serializable<MYcomponent, Component>("name");
	template<typename Obj, typename... Bases>
	struct register_serializable {
		register_serializable(const char *name) {
			if (detail::schema_registry::is_type_already_registered(typeid(Obj))) return;
			detail::schema_registry::register_new_schema_for(typeid(Obj), name, std::move(std::make_unique<typename serializable<Obj, Bases...>::schema>(name)));
		}
	};

	// The in_registry argument only makes sure the schema 
	template<typename Obj>
	const schema_base& lookup_schema_for() {
		return lookup_schema_for(typeid(Obj));
	}
};
