#pragma once

#include "canvas.h"
#include "camera.h"
#include <mage/entity/scene.h>

namespace mage::draw {
	// Draws the scene, originating at camera, onto the canvas target. The returned matrix is
	// the transform from canvas coordinates to world coordinates.
	math::mat3 draw_scene(canvas& target, const camera& camera, entity::scene& scene, bool framed=false);
}
