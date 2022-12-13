#include "loader.h"
#include "mage/data/format.h"
#include "mage/prefab/prefab.h"

namespace mage::prefab {
    void load_scene(data::serializer &loader, entity::scene &sc) {
        loader.for_all_loaded<entity::entity>([&](std::shared_ptr<entity::entity>&& ent){
            sc.spawn(std::move(ent));
        });
        loader.for_all_loaded<instance>([&](std::shared_ptr<instance>&& pfb){
            sc.spawn_tree(pfb->create_entity_tree());
        });
    }

    std::shared_ptr<entity::entity> instance::create_entity_tree() const {
        std::shared_ptr<entity::entity> res;
        for (auto& ef : efs) {
            if (ef->supports_layering() && !res) {
                res = std::make_shared<entity::entity>();
                ef->build(res);
            }
            else if (!ef->supports_layering() && !res) {
                ef->build(res);
            }
            else if (ef->supports_layering() && res) {
                ef->build(res);
            }
            else if (!ef->supports_layering() && res) throw std::runtime_error("cannot use non-layerable prefab as step");
        }
        if (!res) res = std::make_shared<entity::entity>();
        res->position() = position;
        res->angle() = angle;
        res->scale() = scale;
        res->name = name;
        for (const auto& c : added) {
            res->attach_component(c);
        }
        for (const auto& c : extra_children) {
            c->set_parent(res.get());
        }
        return res;
    }

    auto prefab_serz = data::register_serializable<instance>("mage::prefab::instance");

    void prefab::build(std::shared_ptr<entity::entity> &on) const {
        // Recreate entity tree.
        loaded_collection_holder.instantiate_loaded_parameters();
        try {
            auto root = loaded_collection_holder.single_loaded<root_marker>();
            if (!root) throw data::format_error("missing root_marker in prefab");
            if (root->as_ent) on = root->as_ent;
            else on = root->as_nested->create_entity_tree();
            
            loaded_collection_holder.clear_loaded();
        } catch (...) {
            loaded_collection_holder.clear_loaded();
            throw;
        }
    }

    prefab::prefab(const data::collection_node& cn) {
        loaded_collection_holder.read_parameters_from(cn);
    }

    std::shared_ptr<const entity_factory> disk_prefab_adapter::do_load_from(asset::blob &from) {
        return std::make_shared<prefab>(asset::load_from_blob(from).as_subnode<data::collection_node>());
    }

    data::register_serializable<prefab::root_marker> prefab::rm_serz = data::register_serializable<prefab::root_marker>("mage::prefab::root_marker");

    void add_child_factory::build(std::shared_ptr<entity::entity> &on) const {
        auto chld = this->inner->create_entity_tree();
        chld->set_parent(on.get());
    }

    auto acf_serz = data::register_serializable<add_child_factory, entity_factory>("mage::prefab::add_child_factory");
}
