#pragma once

#include "mage/math/vec.h"
#include "mage/data/serializer.h"

namespace mage::math {
	struct mat3 {
		// data[row][column];
		double data[3][3];
		
		constexpr mat3() : data{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}} {}
		constexpr mat3(double a, double b, double c,
			 double d, double e, double f,
			 double g, double h, double i) : data{{a, b, c}, {d, e, f}, {g, h, i}} {}
		constexpr mat3(double a, double b,
			 double c, double d) : data{{a, b, 0}, {c, d, 0}, {0, 0, 1}} {}

		constexpr static mat3 translate(const vec2& by) noexcept {
			return mat3(1, 0, by.x,
					    0, 1, by.y,
						0, 0, 1);
		}
		constexpr static mat3 rotate(double angle) {
			return mat3(cos(angle), -sin(angle), sin(angle), cos(angle));
		}
		constexpr static mat3 scale(const vec2& by) noexcept {
			return mat3(by.x, 0, 0, by.y);
		}

		void decompose(vec2& translation, vec2& scale, double angle) const;
		math::vec2 translation() const;
		math::vec2 scaling() const;
		double rotation() const;

		mat3& operator*=(const mat3& other) noexcept; 
		mat3 operator*(const mat3& rhs) const noexcept;
		vec3 operator*(const vec3& rhs) const noexcept;

		mat3 inverse() const;
		double determinant() const;
	};

	void from_value_t(mat3& out, const data::value_t& dv, data::serializer&);
	data::value_t to_value_t(const mat3& v, data::serializer&);
};
