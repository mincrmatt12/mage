#pragma once

#include "node.h"
#include "serializer.h"
#include <type_traits>
#include <algorithm>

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

		template<typename Enum, size_t NameLen>
			requires std::is_enum_v<Enum>
		struct enum_spec {
			using param_type = Enum;
			constexpr enum_spec(Enum e, const char (&str)[NameLen]) : member(e), name(str) {}

			inline bool load(Enum& tgt, const std::string& key) const {
				if (key == name.value) {
					tgt = member;
					return true;
				}
				return false;
			}

			inline bool save(const Enum& tgt, std::string& key) const {
				if (tgt == member) {
					key = name.value;
					return true;
				}
				return false;
			}

			Enum member;
			static_string<NameLen> name;
		};

		// Verify the enum_specs given are self-consistent.
		template<enum_spec First, enum_spec... Last>
		struct enum_spec_meta {
			using param_kind = typename decltype(First)::param_type;
			static constexpr inline bool ok = (std::is_same_v<param_kind, typename decltype(Last)::param_type> && ...);
		};

		template<detail::enum_spec ...x>
			requires (sizeof...(x) > 0) && detail::enum_spec_meta<x...>::ok
		struct enum_loader {
			using meta = detail::enum_spec_meta<x...>;

			inline static value_t to_value_t(const typename meta::param_kind& p) {
				std::string result;
				if (!(x.save(p, result) || ...)) throw format_error("got unknown enum value");
				return result;
			}

			inline static void from_value_t(typename meta::param_kind& p, const value_t &vt) {
				if (!std::holds_alternative<std::string>(vt)) throw format_error("expecting string for enum, got something else");
				const std::string& st = std::get<std::string>(vt);

				if (!(x.load(p, st) || ...)) throw format_error("unknown enum value " + st);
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

	// Define free functions for use with ADL via to_value_t/from_value_t for the given enum, using
	// the given member declarations from ENUM_MEMBER.
	//
	// Used as
	//
	// MAKE_ENUM_LOADER(my_enum,
	//  ENUM_MEMBER(MyA), ENUM_MEMBER(MyB)
	// );
#define MAKE_ENUM_LOADER(type, ...) \
	inline ::mage::data::value_t to_value_t(const type& p, ::mage::data::serializer &) { \
		using ENUM_T = type; \
		return ::mage::data::detail::enum_loader<__VA_ARGS__>::to_value_t(p); \
	} \
	inline void from_value_t(type& p, const ::mage::data::value_t& vt, ::mage::data::serializer &) { \
		using ENUM_T = type; \
		::mage::data::detail::enum_loader<__VA_ARGS__>::from_value_t(p, vt); \
	}

#define ENUM_MEMBER(f) ::mage::data::detail::enum_spec(ENUM_T::f, #f)
}
