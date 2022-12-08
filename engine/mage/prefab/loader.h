#pragma once

#include "mage/data/node.h"
#include "mage/entity/scene.h"

namespace mage::prefab {
	void load_scene(data::serializer& loader, entity::scene& sc);
}
