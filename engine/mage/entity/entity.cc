#include "entity.h"
#include "scene.h"
#include "mage/data/format.h"

namespace mage::entity {
    void entity::attach_component(const std::shared_ptr<component> &new_component) {
        if (is_dead()) throw std::logic_error("cannot attach component to dead entity");
        auto * comp = new_component.get();
        components.insert(std::make_pair(std::type_index(typeid(*comp)), new_component));
        comp->attach(this);
        events.fire(evt::new_component_event{comp});
        if (is_alive()) ec->events.fire(evt::new_component_event{comp});
    }

    component * entity::lookup_component(const std::type_info& component_type) {
        if (!components.contains(component_type)) return nullptr;
        return (*components.lower_bound(component_type)).second.get();
    }
    const component * entity::lookup_component(const std::type_info& component_type) const {
        if (!components.contains(component_type)) return nullptr;
        return (*components.lower_bound(component_type)).second.get();
    }

    entity::~entity() {
        while (!children.empty()) {
            auto chld = *children.begin();
            if (chld->get_parent()) chld->set_parent(nullptr);
            else children.erase(chld);
        }
    }

    void entity::kill() {
        if (dead)
            return;
        dead = true;
        set_parent(nullptr);
        while (!children.empty()) {
            (*children.begin())->kill();
        }
        events.fire(evt::killed_event{this});
        // Emit global component del events
        for (auto &[_, v] : components) {
            events.fire(evt::del_component_event{v.get()});
            ec->events.fire(evt::del_component_event{v.get()});
        }
        ec->events.fire(evt::killed_event{this});
        ec->remove(our_handle);
    }

    void entity::set_parent(entity *new_parent) {
        if (auto x = parent.lock()) x->children.erase(this->shared_from_this());
        if (!new_parent) {
            parent.reset();
            return;
        }
        parent = new_parent->weak_from_this();
        new_parent->children.insert(this->shared_from_this());
    }

    void entity::spawn(::mage::entity::scene *sc, ::mage::entity::entity_collection *ec) {
        if (this->scene != nullptr || has_spawned)
            throw std::logic_error("attempt to respawn");
        this->scene = sc;
        this->ec = ec;
        our_handle = ec->spawn(shared_from_this());
        has_spawned = true;
        events.fire(evt::spawned_event{this});
        ec->events.fire(evt::spawned_event{this});
        // Emit global component add events
        for (auto &[_, v] : components) ec->events.fire(evt::new_component_event{v.get()});
    }

    void entity::spawn_tree(::mage::entity::scene *sc, ::mage::entity::entity_collection *ec) {
        if (this->scene != nullptr || has_spawned)
            throw std::logic_error("attempt to respawn");
        for (auto chld : children) chld->spawn_tree(sc, ec);
        spawn(sc, ec);
    }

    math::aabb entity::get_bounding_box() const {
        math::aabb box;
        bool f = false;
        for (const auto &[_, v] : components) {
            if (v->has_bounding_box()) {
                if (!f) {
                    f = true;
                    box = v->get_bounding_box();
                } 
                else {
                    box.enlarge_to_contain(v->get_bounding_box());
                }
            }
        }
        return box;
    }

    auto entity_serz = data::register_serializable<::mage::entity::entity>("mage::entity::entity");
}
