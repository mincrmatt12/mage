#include "node.h"
#include "serializer.h"

namespace mage::data {
	namespace detail {
		template<size_t Len>
		struct static_string {
			constexpr static_string(const char (&str)[Len]) {
				std::copy_n(str, Len, value);
			}

			char value[Len];
		};

		template<typename Params, typename Field, size_t FieldLen>
		struct field_spec {
			using param_type = Params;

			constexpr field_spec(const char (&str)[FieldLen], Field Params::* field) :
				name(str), field(field) {}

			constexpr field_spec(const char (&str)[FieldLen], Field Params::* field, bool opt) :
				name(str), field(field), opt(opt) {}

			inline void load(Params& p, const node& cn, serializer &s) const {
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

			static_string<FieldLen> name;
			Field Params::* field;
			bool opt = false;
		};

		template<field_spec First, field_spec... Last>
		struct field_spec_meta {
			using param_kind = typename decltype(First)::param_type;
			static constexpr inline bool ok = (std::is_same_v<param_kind, typename decltype(Last)::param_type> && ...);
		};

		template<detail::field_spec ...x>
			requires (sizeof...(x) > 0) && detail::field_spec_meta<x...>::ok
		struct pod_loader {
			using meta = detail::field_spec_meta<x...>;

			inline static value_t to_value_t(const typename meta::param_kind& p, serializer &s) {
				auto res = value_t::new_compound();
				auto &dat = res.as_subnode<node>();

				using ::mage::data::to_value_t;

				((dat.data[x.name.value] = to_value_t(p.*(x.field), s)), ...);

				return res;
			}

			inline static void from_value_t(typename meta::param_kind& p, const value_t &vt, serializer &s) {
				if (!vt.holds_subnode()) throw format_error("expecting container, got primitive");
				const auto& dat = vt.as_subnode<node>();

				using ::mage::data::from_value_t;
				(x.load(p, dat, s), ...);
			}
		};
	}

#define POD_FIELD(f) ::mage::data::detail::field_spec(#f, &T::f)
#define POD_OPT_FIELD(f) ::mage::data::detail::field_spec(#f, &T::f, true)
#define MAKE_POD_FRIEND_LOADER(type, ...) \
	friend ::mage::data::value_t to_value_t(const type& p, ::mage::data::serializer &s) { \
		using T = type; \
		return ::mage::data::detail::pod_loader<__VA_ARGS__>::to_value_t(p, s); \
	} \
	friend void from_value_t(type& p, const ::mage::data::value_t& vt, ::mage::data::serializer& s) { \
		using T = type; \
		::mage::data::detail::pod_loader<__VA_ARGS__>::from_value_t(p, vt, s); \
    }
}
