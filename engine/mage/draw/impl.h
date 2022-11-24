#pragma once

#include "canvas.h"
#include "camera.h"
#include <mage/entity/scene.h>

namespace mage::draw {
	void draw_scene(canvas& target, const camera& camera, entity::scene& scene);
}
