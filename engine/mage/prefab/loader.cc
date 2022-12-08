#include "loader.h"
#include "mage/prefab/prefab.h"

namespace mage::prefab {
    void load_scene(data::serializer &loader, entity::scene &sc) {
        loader.for_all_loaded<entity::entity>([&](std::shared_ptr<entity::entity>&& ent){
            sc.spawn(std::move(ent));
        });
        loader.for_all_loaded<prefab>([&](std::shared_ptr<prefab>&& pfb){
            pfb->load_into_scene(sc);
        });
    }
}
