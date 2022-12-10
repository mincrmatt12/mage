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
		math::vec2 translation() const {
			return {data[0][2], data[1][2]};
		}
		math::vec2 scaling() const;
		double rotation() const;

		// These are mostly declared inline to try and help the compiler prove they're pure.

		mat3& operator*=(const mat3& other) noexcept {
			return (*this) = (*this) * other;
		}

		mat3 operator*(const mat3& rhs) const noexcept {
#define a data[0]
#define b data[1]
#define c data[2]
#define d rhs.data[0]
#define e rhs.data[1]
#define f rhs.data[2]
			return {
				a[0]*d[0] + a[1]*e[0] + a[2]*f[0], a[0]*d[1] + a[1]*e[1] + a[2]*f[1], a[0]*d[2] + a[1]*e[2] + a[2]*f[2],
				b[0]*d[0] + b[1]*e[0] + b[2]*f[0], b[0]*d[1] + b[1]*e[1] + b[2]*f[1], b[0]*d[2] + b[1]*e[2] + b[2]*f[2],
				c[0]*d[0] + c[1]*e[0] + c[2]*f[0], c[0]*d[1] + c[1]*e[1] + c[2]*f[1], c[0]*d[2] + c[1]*e[2] + c[2]*f[2],
			};
#undef f
#undef e
#undef d
		}

		vec3 operator*(const vec3& o) const noexcept {
			return {
				a[0] * o.x + a[1] * o.y + a[2] * o.w,
				b[0] * o.x + b[1] * o.y + b[2] * o.w,
				c[0] * o.x + c[1] * o.y + c[2] * o.w,
			};
		}

		double determinant() const {
			return a[0] * (b[1] * c[2] - c[1] * b[2])
				-  b[0] * (a[1] * c[2] - c[1] * a[2])
				+  c[0] * (a[1] * b[2] - b[1] * a[2]);
		}
#undef c
#undef b
#undef a

		mat3 inverse() const {
			double det = determinant();
			if (det < std::numeric_limits<double>::epsilon()) throw std::domain_error("singular matrix");
			det = 1./det;
			mat3 inv;
			inv.data[0][0] =   (data[1][1] * data[2][2] - data[2][1] * data[1][2]) * det;
			inv.data[1][0] = - (data[1][0] * data[2][2] - data[2][0] * data[1][2]) * det;
			inv.data[2][0] =   (data[1][0] * data[2][1] - data[2][0] * data[1][1]) * det;
			inv.data[0][1] = - (data[0][1] * data[2][2] - data[2][1] * data[0][2]) * det;
			inv.data[1][1] =   (data[0][0] * data[2][2] - data[2][0] * data[0][2]) * det;
			inv.data[2][1] = - (data[0][0] * data[2][1] - data[2][0] * data[0][1]) * det;
			inv.data[0][2] =   (data[0][1] * data[1][2] - data[1][1] * data[0][2]) * det;
			inv.data[1][2] = - (data[0][0] * data[1][2] - data[1][0] * data[0][2]) * det;
			inv.data[2][2] =   (data[0][0] * data[1][1] - data[1][0] * data[0][1]) * det;
			return inv;
		}
	};

	void from_value_t(mat3& out, const data::value_t& dv, data::serializer&);
	data::value_t to_value_t(const mat3& v, data::serializer&);
};
