#include "camera.h"
#include "mage/entity/entity.h"

namespace mage::draw {
    camera local_camera::get_transformed() {
        auto res = referencing;
        res.view_transform = res.view_transform * get_parent_entity()->world_transform().inverse();
        return res;
    }
}
