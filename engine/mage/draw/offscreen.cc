#include "offscreen.h"
#include "mage/draw/renderer.h"
#include "mage/entity/entity.h"

namespace mage::draw {
    void despawn_if_offscreen::on_attach() {
        entity::behaviour::on_attach();
        for (auto x : get_parent_entity()->lookup_components<mage::draw::renderer>()) {
            x->rendered().register_handler(*this);
        }
        get_parent_entity()->component_added().register_handler(*this);
    }

    void despawn_if_offscreen::on(const event::empty_event& e) {
        remaining = params.timeout;
    }

    void despawn_if_offscreen::on(const entity::evt::new_component_event& nce) {
        if (auto * r = dynamic_cast<renderer *>(nce.ent)) r->rendered().register_handler(*this);
    }

    void despawn_if_offscreen::tick() {
        if (remaining == -2) remaining = params.timeout;
        --remaining;

        if (remaining < 0) {
            auto target = get_parent_entity();
            int i = params.entire_tree;
            while (i-- && target->get_parent()) target = target->get_parent();
            target->kill();
        }
    }

    auto offscreen_serz = data::register_serializable<despawn_if_offscreen, entity::component, entity::behaviour>("mage::draw::despawn_if_offscreen");
}
