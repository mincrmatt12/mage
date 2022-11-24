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

		aabb& offset(const vec2 &off);
		aabb& inflate(const vec2 &sz);
		
		bool inside(const vec2& pt)  const noexcept;
		bool inside(const aabb& o)   const noexcept;
		bool overlaps(const aabb& o) const noexcept;

		bool enlarge_to_contain(const aabb& o);
		bool enlarge_to_contain(const vec2& pt);

		// pos = min corner; siz == size
		vec2 pos, siz;

		MAKE_POD_FRIEND_LOADER(aabb,
			POD_FIELD(pos),
			POD_FIELD(siz)
		);
	};
}
