#include "offscreen.h"
#include "mage/draw/renderer.h"
#include "mage/entity/entity.h"

namespace mage::draw {
    void despawn_if_offscreen::on_attach() {
        entity::behaviour::on_attach();
        auto renders = get_parent_entity()->lookup_components<mage::draw::renderer>();
        for (auto x = renders.first; x != renders.second; ++x) 
            static_cast<renderer &>(*x->second).rendered().register_handler(*this);
        get_parent_entity()->component_added().register_handler(*this);
    }

    void despawn_if_offscreen::on(const event::empty_event& e) {
        remaining = timeout;
    }

    void despawn_if_offscreen::on(const entity::evt::new_component_event& nce) {
        if (auto * r = dynamic_cast<renderer *>(nce.ent)) r->rendered().register_handler(*this);
    }

    void despawn_if_offscreen::tick() {
        if (remaining == -2) remaining = timeout;
        --remaining;

        if (remaining < 0) get_parent_entity()->kill();
    }

    auto offscreen_serz = data::register_serializable<despawn_if_offscreen, entity::component, entity::behaviour>("mage::draw::despawn_if_offscreen");
}
