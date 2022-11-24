#pragma once

#include "node.h"
#include "serializer.h"

// Helper declarations for quickly defining to_value_t and from_value_t in trivial cases.

namespace mage::data {
	namespace detail {
		// A string that can be passed as a template parameter.
		template<size_t Len>
		struct static_string {
			constexpr static_string(const char (&str)[Len]) {
				std::copy_n(str, Len, value);
			}

			char value[Len];
		};

		// A record containing a field's serialized name as well as a member pointer for it.
		template<typename Params, typename Field, size_t FieldLen>
		struct field_spec {
			using param_type = Params;

			// Create a field_spec for a mandatory member.
			constexpr field_spec(const char (&str)[FieldLen], Field Params::* field) :
				name(str), field(field) {}

			// Create a field_spec for a potentially optional member. Values not provided
			// are left as whatever the default constructor sets.
			constexpr field_spec(const char (&str)[FieldLen], Field Params::* field, bool opt) :
				name(str), field(field), opt(opt) {}

			inline void load(Params& p, const node& cn, serializer &s) const {
				using ::mage::data::from_value_t;

				try {
					if (!cn.data.contains(name.value)) {
						if (opt) return;
						throw format_error("missing value for field " + std::string(name.value));
					}
					from_value_t(p.*field, cn.data.at(name.value), s);
				}
				catch (const std::bad_variant_access& bve) {
					throw format_error("wrong field type on " + std::string(name.value));
				}
			}

			inline void save(const Params& p, node& cn, serializer &s) const {
				using ::mage::data::to_value_t;

				cn.data[name.value] = to_value_t(p.*field, s);
			}

			static_string<FieldLen> name;
			Field Params::* field;
			bool opt = false;
		};

		// Verify the field_specs given are self-consistent.
		template<field_spec First, field_spec... Last>
		struct field_spec_meta {
			using param_kind = typename decltype(First)::param_type;
			static constexpr inline bool ok = (std::is_same_v<param_kind, typename decltype(Last)::param_type> && ...);
		};

		// Generate static member versions of to_value_t for a given type via a set of field_specs.
		template<detail::field_spec ...x>
			requires (sizeof...(x) > 0) && detail::field_spec_meta<x...>::ok
		struct pod_loader {
			using meta = detail::field_spec_meta<x...>;

			inline static value_t to_value_t(const typename meta::param_kind& p, serializer &s) {
				auto res = value_t::new_compound();
				auto &dat = res.as_subnode<node>();

				using ::mage::data::to_value_t;

				(x.save(p, dat, s), ...);

				return res;
			}

			inline static void from_value_t(typename meta::param_kind& p, const value_t &vt, serializer &s) {
				if (!vt.holds_subnode_of<node>()) throw format_error("expecting container, got primitive");
				const auto& dat = vt.as_subnode<node>();

				(x.load(p, dat, s), ...);
			}
		};
	}

	// Define friend member functions for use with ADL via to_value_t/from_value_t for the given type, using
	// the given field specifications (from POD_FIELD or POD_OPT_FIELD).
	//
	// Used as
	//
	// MAKE_POD_FRIEND_LOADER(params_t,
	// 	POS_FIELD(a), POD_FIELD(b), POD_OPT_FIELD(optional)
	// )
	//
	// inside the declaration of params_t.
#define MAKE_POD_FRIEND_LOADER(type, ...) \
	friend ::mage::data::value_t to_value_t(const type& p, ::mage::data::serializer &s) { \
		using POD_T = type; \
		return ::mage::data::detail::pod_loader<__VA_ARGS__>::to_value_t(p, s); \
	} \
	friend void from_value_t(type& p, const ::mage::data::value_t& vt, ::mage::data::serializer& s) { \
		using POD_T = type; \
		::mage::data::detail::pod_loader<__VA_ARGS__>::from_value_t(p, vt, s); \
    }

	// Define free functions for use with ADL via to_value_t/from_value_t for the given type, using
	// the given field specifications (from POD_FIELD or POD_OPT_FIELD).
	//
	// Used as
	//
	// MAKE_POD_LOADER(params_t,
	// 	POS_FIELD(a), POD_FIELD(b), POD_OPT_FIELD(optional)
	// )
	//
	// outside the declaration of params_t. Allows adding save/load functionality to types declared outside of 
	// the engine/game code.
#define MAKE_POD_LOADER(type, ...) \
	inline ::mage::data::value_t to_value_t(const type& p, ::mage::data::serializer &s) { \
		using POD_T = type; \
		return ::mage::data::detail::pod_loader<__VA_ARGS__>::to_value_t(p, s); \
	} \
	inline void from_value_t(type& p, const ::mage::data::value_t& vt, ::mage::data::serializer& s) { \
		using POD_T = type; \
		::mage::data::detail::pod_loader<__VA_ARGS__>::from_value_t(p, vt, s); \
    }

	// Declare the given field name as a mandatory field
#define POD_FIELD(f) ::mage::data::detail::field_spec(#f, &POD_T::f)
	// Declare the given field name as an optional field
#define POD_OPT_FIELD(f) ::mage::data::detail::field_spec(#f, &POD_T::f, true)
}
