#pragma once

#include "mage/math/vec.h"

namespace mage::math {
	struct mat3 {
		// data[row][column];
		double data[3][3];
		
		mat3() : data{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}} {}
		mat3(double scale) : data{{scale, 0, 0}, {0, scale, 0}, {0, 0, scale}} {}

		static mat3 translate(const vec2& by);
		static mat3 rotate(double angle);

		void decompose(vec2& translation, vec2& scale, double angle) const;

		mat3 operator*=(const mat3& other);
		mat3 operator*(const mat3& rhs) const;
		vec3 operator*(const vec3& rhs) const;

		mat3 inverse() const;
		double determinant() const;
	};
};
