#include "renderer.h"

namespace mage::draw {
	math::aabb renderer::get_bounding_box() const {
		math::aabb box = pieces.front()->get_bounding_box();
		for (auto x = ++pieces.begin(); x != pieces.end(); ++x) box.enlarge_to_contain((*x)->get_bounding_box());
		return box;
	}

    void renderer::add_renderable(std::shared_ptr<renderable> &&r) {
        pieces.push_back(std::move(r));
    }
}
