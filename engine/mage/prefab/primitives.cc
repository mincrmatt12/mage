#include "primitives.h"
#include "mage/collide/collidable.h"
#include "mage/draw/renderer.h"

namespace mage::prefab {
    void box::build(std::shared_ptr<entity::entity>& ent) const {
        auto aabb = mage::math::aabb(-params.size/2, params.size);
        aabb.offset(params.offset);
        if (params.visible) {
            auto * renderer = ent->create_component<mage::draw::renderer>();
            if (!from_tex)
                renderer->add_renderable(std::make_shared<mage::draw::fill_renderable>(aabb, params.content));
            else
                renderer->add_renderable(std::make_shared<mage::draw::texture_renderable>(aabb, from_tex));
            renderer->set_all_height(params.r_height);
        }
        if (params.solid) {
            auto * collidable = ent->create_component<mage::collide::collidable>();
            auto& cll = collidable->add_collider(mage::collide::collider(aabb));
            cll.layer = params.c_height;
            cll.depth = params.c_depth;
            cll.honors_transform = params.support_scale;
        }
    }

    auto box_serz = data::register_serializable<box, entity_factory>("mage::prefab::box");

    void border_collision::build(std::shared_ptr<entity::entity>& ent) const {
        auto * collidable = ent->create_component<mage::collide::collidable>();
        auto& west = collidable->add_collider(math::aabb({params.around_box.min().x - 1, params.around_box.min().y - 1},
                                                         {1,                             params.around_box.siz.y   + 2}));
        auto& east = collidable->add_collider(math::aabb({params.around_box.max().x    , params.around_box.min().y - 1},
                                                         {1,                             params.around_box.siz.y   + 2}));
        auto& soth = collidable->add_collider(math::aabb({params.around_box.min().x - 1, params.around_box.min().y - 1},
                                                         {params.around_box.siz.x + 2,   1                            }));
        auto& nrth = collidable->add_collider(math::aabb({params.around_box.min().x - 1, params.around_box.max().y    },
                                                         {params.around_box.siz.x + 2,   1                            }));
        west.depth = east.depth = soth.depth = nrth.depth = params.depth;
        west.layer = east.layer = soth.layer = nrth.layer = params.layer;
    }

    auto bcl_serz = data::register_serializable<border_collision, entity_factory>("mage::prefab::border_collision");

    void visible_label::build(std::shared_ptr<entity::entity>& ent) const {
        auto size = params.spacing * params.text.size();
        auto center_pos = math::vec2(-size / 2, params.line);
        auto mat = math::mat3::rotate(params.angle);

        auto * renderer = ent->create_component<mage::draw::renderer>();

        for (auto c : params.text) {
            auto box = math::aabb(-params.box_size / 2, params.box_size);
            box.offset(mat * center_pos);
            center_pos += math::vec2(params.spacing, 0);
            auto style = params.char_style;
            style.c = c;
            renderer->add_renderable(std::make_shared<draw::point_renderable>(box, style));
        }

        renderer->set_all_height(params.r_height);
    }

    auto vl = data::register_serializable<visible_label, entity_factory>("mage::prefab::visible_label");
}
