#pragma once

#include "target.h"
#include <mage/entity/component.h>
#include <mage/data/format.h>
#include <mage/math/aabb.h>

namespace mage::entity {struct scene;}

namespace mage::draw {
	struct camera;

	struct renderable {
		virtual ~renderable();

		virtual void draw(render_target& into) = 0;
		virtual const math::aabb& get_bounding_box() const = 0;

		enum struct rounding_mode : uint8_t {
			PreserveSize,       // When drawing, keep the on-screen size from changing due to non-grid aligned positions.
			PreservePosition    // When drawing, keep the bounding box's edges as close to where they should be, even if this
								// would deform the shape.
		};

		virtual rounding_mode get_rounding_mode() const noexcept {
			return rounding_mode::PreserveSize;
		}
	};

	struct renderer : entity::component {
		friend void draw_scene(canvas& target, const camera& camera, entity::scene& scene);

		void add_renderable(std::shared_ptr<renderable>&& r);
	private:
		std::list<std::shared_ptr<renderable>> pieces;
	};

	// Some basic renderers:
	struct fill_renderable : renderable {
		math::aabb box;
		character content;

		void draw(render_target &into) override {into.draw_texture_mapped(box, [&](auto){return content;});}
		const math::aabb & get_bounding_box() const override {return box;}
	};
};
