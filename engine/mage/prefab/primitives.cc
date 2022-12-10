#include "primitives.h"
#include "mage/collide/collidable.h"
#include "mage/draw/renderer.h"

namespace mage::prefab {
    void box::build(std::shared_ptr<entity::entity>& ent) const {
        auto aabb = mage::math::aabb(-params.size/2, params.size);
        aabb.offset(params.offset);
        auto * renderer = ent->create_component<mage::draw::renderer>();
        renderer->add_renderable(std::make_shared<mage::draw::fill_renderable>(aabb, params.content));
        renderer->set_all_height(params.r_height);
        if (params.solid) {
            auto * collidable = ent->create_component<mage::collide::collidable>();
            auto& cll = collidable->add_collider(mage::collide::collider(aabb));
            cll.layer = params.c_height;
            cll.honors_transform = params.support_scale;
        }
    }

    auto box_serz = data::register_serializable<box, entity_factory>("mage::prefab::box");
}
