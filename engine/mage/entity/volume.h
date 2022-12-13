#pragma once

#include "mage/math/aabb.h"

namespace mage::entity {
	struct may_have_box {
		virtual bool       has_bounding_box() const = 0;
		virtual math::aabb get_bounding_box() const = 0;

		// Return the minimally sized bounding box comprising all bounding boxes provided by the iterator's contents.
		template<typename Iter>
			requires requires (Iter i) {{**i} -> std::convertible_to<const may_have_box &>;}
		static math::aabb aggregate(Iter begin, Iter end) {
			math::aabb result{}; bool f = false;
			for (; begin != end; ++begin) {
				auto x = *begin;
				if (!x->has_bounding_box()) continue;
				if (!f) {result = x->get_bounding_box(); f = true;}
				else result.enlarge_to_contain(x->get_bounding_box());
			}
			return result;
		}

		// Return the minimally sized bounding box comprising all bounding boxes provided by the iterator's contents.
		template<typename Iter>
			requires requires (Iter i) {{*i} -> std::convertible_to<const may_have_box &>;}
		static math::aabb aggregate(Iter begin, Iter end) {
			math::aabb result{}; bool f = false;
			for (; begin != end; ++begin) {
				auto x = *begin;
				if (!x.has_bounding_box()) continue;
				if (!f) {result = x.get_bounding_box(); f = true;}
				else result.enlarge_to_contain(x.get_bounding_box());
			}
			return result;
		}
	};

	struct must_have_box : may_have_box {
		bool has_bounding_box() const override {return true;}
	};
}
