#include "prefab.h"
#include "mage/data/format.h"

namespace mage::prefab {
    std::shared_ptr<entity::entity> prefab::load_into_scene(entity::scene &sc) {
        auto res = std::make_shared<entity::entity>();
        for (auto& ef : efs) ef->build(res.get());
        res->position() = position;
        res->scale() = scale;
        res->angle() = angle;
        res->name = name;
        for (const auto& c : added) {
            res->attach_component(c);
        }
        // TODO: should be spawn_tree
        sc.spawn(std::shared_ptr(res));
        return res;
    }

    auto prefab_serz = data::register_serializable<prefab>("mage::prefab::prefab");
}
