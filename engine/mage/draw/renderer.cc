#include "renderer.h"

namespace mage::draw {
	math::aabb renderer::get_bounding_box() const {
        return entity::may_have_box::aggregate(pieces.begin(), pieces.end());
	}

    void renderer::add_renderable(std::shared_ptr<renderable> &&r) {
        pieces.push_back(std::move(r));
    }

    auto renderer_serz = data::register_serializable<renderer, entity::component>("mage::draw::renderer");
    auto fill_renderable_serz = data::register_serializable<fill_renderable, renderable>("mage::draw::fill_renderable");
}
