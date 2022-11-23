#pragma once

#include <type_traits>
#include <mage/data/pod.h>
#include <compare>

namespace mage::math {
	struct vec2 {
		double x, y;

		MAKE_POD_FRIEND_LOADER(vec2,
			POD_FIELD(x), POD_FIELD(y)
		);

		auto operator<=>(const vec2& other) const noexcept {
			return std::tie(x, y) <=> std::tie(other.x, other.y);
		}

#define op(O) vec2  operator O   (const vec2& o) const noexcept { return {x O o.x, y O o.y}; } \
			  vec2& operator O##=(const vec2& o)       noexcept { x = x O o.x; y = y O o.y; return *this; }

		op(+);
		op(-);
		op(*);
		op(/);
		

	};
}
