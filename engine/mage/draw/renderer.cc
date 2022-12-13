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
    auto tex_renderable_serz = data::register_serializable<texture_renderable, renderable>("mage::draw::texture_renderable");
    auto p_renderable_serz = data::register_serializable<point_renderable, renderable>("mage::draw::point_renderable");

    void texture_renderable::draw(render_target &into) {
        auto img = texture->get_image();
        into.draw_texture_mapped(box, [&](const auto& pos){
            double tpx = pos.x * (img->width - 1);
            double tpy = pos.y * (img->height - 1);
            return img->at(std::clamp<size_t>(std::round(tpx), 0, img->width - 1), 
                           std::clamp<size_t>(std::round(tpy), 0, img->height - 1)
            );
        });
    }

    void point_renderable::draw(render_target &into) {
        math::ivec2 pos = into.view_map * params.box.mid();
        if (into.texture.underlying().contains(pos)) into.texture.at(pos.x, pos.y) = params.content;
    }
}
