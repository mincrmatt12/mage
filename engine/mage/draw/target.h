#pragma once

#include "canvas.h"
#include "mage/math/aabb.h"
#include "mage/math/mat.h"

namespace mage::draw {
	struct render_target {
		// Target proxy to draw characters into.
		z_buffer_proxy& texture;
		// Transform from canvas coordinates to local coordinates of the renderer/entity.
		math::mat3 texture_map;
		// Transform from local coordinates to canvas coordinates.
		math::mat3 view_map;

		// Runs a "shader routine" to compute each character in the final drawn image. The coordinates passed to it are scaled
		// from 0-1 to fit in the given uv_box.
		template<typename Func>
		void draw_texture_mapped(const math::aabb &uv_box, Func&& func) {
			for (size_t y = 0; y < texture.underlying().height; ++y) {
				for (size_t x = 0; x < texture.underlying().width; ++x) {
					math::vec2 local_pos = texture_map * math::vec2(x + 0.5, y + 0.5);
					if (!uv_box.inside(local_pos)) continue;
					auto uv_local_pos = (local_pos - uv_box.min()) / uv_box.siz;
					auto chr = func(uv_local_pos);
					if (!chr.m) continue;
					texture.at(x, y) = chr;
				}
			}
		}
	};
}
