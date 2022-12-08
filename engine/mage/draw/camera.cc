#include "camera.h"
#include "mage/data/format.h"
#include "mage/entity/entity.h"

namespace mage::draw {
    camera local_camera::get_transformed() {
        auto res = referencing;
        res.view_transform = res.view_transform * get_parent_entity()->world_transform().inverse();
        return res;
    }

    auto local_camera_serz = data::register_serializable<local_camera, entity::component>("mage::draw::local_camera");
}
