#include "mat.h"
#include <limits>

namespace mage::math {
    mat3& mat3::operator*=(const mat3& other) noexcept {
        return (*this) = (*this) * other;
    }

    mat3 mat3::operator*(const mat3& rhs) const noexcept {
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

    vec3 mat3::operator*(const vec3& o) const noexcept {
        return {
			a[0] * o.x + a[1] * o.y + a[2] * o.w,
			b[0] * o.x + b[1] * o.y + b[2] * o.w,
			c[0] * o.x + c[1] * o.y + c[2] * o.w,
		};
    }

    double mat3::determinant() const {
        return a[0] * (b[1] * c[2] - c[1] * b[2])
            -  b[0] * (a[1] * c[2] - c[1] * a[2])
            +  c[0] * (a[1] * b[2] - b[1] * a[2]);
    }
#undef c
#undef b
#undef a

    mat3 mat3::inverse() const {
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

    void from_value_t(mat3& out, const data::value_t& dv, data::serializer&) {
        auto& coll = dv.as_subnode<data::collection_node>();
        if (coll.data.size() != 9) throw data::format_error("mat3 length != 9");
        for (int row = 0; row < 3; ++row)
            for (int col = 0; col < 3; ++col)
                out.data[row][col] = coll.data[row*3+col].as_number<double>();
    }

    data::value_t to_value_t(const mat3 &v, data::serializer &) {
        auto res = data::collection_node();
        res.data.resize(9);
        for (int row = 0; row < 3; ++row)
            for (int col = 0; col < 3; ++col)
                res.data[row*3+col] = v.data[row][col];
        return res;
    }
}
