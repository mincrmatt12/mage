#pragma once

#include <type_traits>
#include <mage/data/pod.h>
#include <compare>
#include <numeric>
#include <cmath>

namespace mage::math {
	constexpr inline double small = 0.000001;

	template<typename I>
		requires std::is_arithmetic_v<I>
	struct tvec2 {
		I x{}, y{};

		// This will bug on GCC <= 11.2 due to issues in its implementation of class template argument deduction. We use
		// clang though so this is staying as-is (it could be replaced with a manually written loader routine)
		MAKE_POD_FRIEND_LOADER(tvec2,
			POD_FIELD(x), POD_FIELD(y)
		);

		constexpr tvec2() {}
		constexpr tvec2(I i) : x(i), y(i) {}
		constexpr tvec2(I x, I y) : x(x), y(y) {}
		template<typename J>
		constexpr tvec2(const tvec2<J> &other) : 
			x(other.x), y(other.y) {}

		template<typename J>
		constexpr operator tvec2<J>() const noexcept {
			return {x, y};
		}

		// Lexicographic sort (useful for letting vec2 be a container key)
		constexpr auto operator<=>(const tvec2& other) const noexcept {
			return std::tie(x, y) <=> std::tie(other.x, other.y);
		}

		constexpr bool operator==(const tvec2& other) const noexcept {
			return std::tie(x, y) == std::tie(other.x, other.y);
		}

		// Operators
#define op(O) constexpr tvec2  operator O   (const tvec2& o) const noexcept { return {x O o.x, y O o.y}; } \
			  constexpr tvec2& operator O##=(const tvec2& o)       noexcept { x = x O o.x; y = y O o.y; return *this; }
		op(+);
		op(-);
		op(*);
		op(/);
#undef op
#define op(O) constexpr tvec2 operator O   (I o) const noexcept { return {x O o, y O o}; } \
			  constexpr tvec2 operator O##=(I o)       noexcept { x = x O o; y = y O o; return *this; }

		op(/);
		op(*);
		constexpr friend tvec2 operator*(I a, const tvec2& b) noexcept { return {b.x * a, b.y * a}; }
#undef op

		constexpr tvec2 operator-() const noexcept {return {-x, -y};}

		// Compute euclidean length of vector.
		double length() const noexcept {
			return std::sqrt(x*x + y*y);
		}

		tvec2 normalize() const noexcept {
			static_assert(std::floating_point<I>, "normalize only works with floating-type vectors");
			auto l = length();
			if (!l) return {};
			return (*this) / l;
		}

		I dot(const tvec2& other) const noexcept {
			return x*other.x + y*other.y;
		}
	};

	using vec2  = tvec2<double>;
	using ivec2 = tvec2<int>;

	struct vec3 {
		double x{}, y{}, w{1};

		MAKE_POD_FRIEND_LOADER(vec3,
			POD_FIELD(x), POD_FIELD(y), POD_OPT_FIELD(w)
		);

		constexpr vec3() {}
		constexpr vec3(double i) : x(i), y(i) {}
		constexpr vec3(double x, double y) : x(x), y(y) {}
		constexpr vec3(double x, double y, double w) : x(x), y(y), w(w) {}
		template<typename J>
		constexpr vec3(const tvec2<J> &other, double w=1) : 
			x(other.x), y(other.y), w(w)  {}

		template<typename J>
		constexpr operator tvec2<J>() const noexcept {
			return {x, y};
		}

		// Lexicographic sort (useful for letting vec3 be a container key)
		constexpr auto operator<=>(const vec3& other) const noexcept {
			return std::tie(x, y, w) <=> std::tie(other.x, other.y, other.w);
		}

		// Operators
#define op(O) constexpr vec3  operator O   (const vec3& o) const noexcept { return {x O o.x, y O o.y, w O o.w}; } \
			  constexpr vec3& operator O##=(const vec3& o)       noexcept { x = x O o.x; y = y O o.y; w = w O w; return *this; }
		op(+);
		op(-);
		op(*);
		op(/);
#undef op
#define op(O) constexpr vec3 operator O   (double o) const noexcept { return {x O o, y O o, w O o}; } \
			  constexpr vec3 operator O##=(double o)       noexcept { x = x O o; y = y O o; w = w O o; return *this; }

		op(/);
		op(*);
		constexpr friend vec3 operator*(double a, const vec3& b) noexcept { return {b.x * a, b.y * a, b.w * a}; }
#undef op
		constexpr vec3 operator-() const noexcept {return {-x, -y, -w};}

		// Compute euclidean length of vector.
		double length() const noexcept {
			return std::sqrt(x*x + y*y + w*w);
		}

		vec3 normalize() const noexcept {
			static_assert(std::floating_point<double>, "normalize only works with floating-type vectors");
			auto l = length();
			if (!l) return {};
			return (*this) / l;
		}

		vec3 normalize_homogenous() const noexcept {
			static_assert(std::floating_point<double>, "normalize only works with floating-type vectors");
			return vec3(vec2(*this).normalize(), w);
		}

		double dot(const vec3& other) const noexcept {
			return x*other.x + y*other.y + w*other.w;
		}
	};
}
