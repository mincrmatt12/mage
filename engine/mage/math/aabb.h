#pragma once

#include "mage/math/mat.h"
#include "vec.h"
#include <mage/data/pod.h>

namespace mage::math {
	struct aabb {
		aabb() {}
		aabb(const vec2 &pos, const vec2 &siz) : pos(pos), siz(siz) {};

		static aabb from_min_max(vec2 min, vec2 max);
		static aabb encompass(const aabb& a, const aabb& b);

		vec2 min() const noexcept {return pos;}
		vec2 max() const noexcept {return pos + siz;}
		vec2 mid() const noexcept {return pos + siz / 2;}
		vec2 top() const noexcept {return pos + vec2(0, siz.y);}
		vec2 right() const noexcept {return pos + vec2(siz.x, 0);}

		aabb& offset(const vec2 &off) {
			pos += off;
			return *this;
		}
		aabb& inflate(const vec2 &sz) {
			pos -= sz;
			siz += sz * 2;
			return *this;
		}
		
		// Returns whether pt/o is inside _this_ (read right-to-left)
		bool inside(const vec2& pt)  const noexcept;
		bool inside(const aabb& o)   const noexcept;

		// Returns whether the given AABB intersects this one.
		bool overlaps(const aabb& o) const noexcept;

		// Returns whether enlarge actually ocurred.
		bool enlarge_to_contain(const aabb& o);
		bool enlarge_to_contain(const vec2& pt);

		// pos = min corner; siz == size
		vec2 pos, siz;

		// Return this AABB shrunk such that it is completely inside the given AABB.
		aabb clip(const aabb& inside) const noexcept;

		MAKE_POD_FRIEND_LOADER(aabb,
			POD_FIELD(pos),
			POD_FIELD(siz)
		);

		// Returns minimally sized bounding box containing the oriented bounding box
		// obtained by transforming other with tr.
		friend aabb operator*(const mat3& tr, const aabb& other);
	};
}
