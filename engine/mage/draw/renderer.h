#pragma once

#include "mage/entity/entity.h"
#include "mage/entity/volume.h"
#include "target.h"
#include <mage/entity/component.h>
#include <mage/data/format.h>
#include <mage/math/aabb.h>

namespace mage::entity {struct scene;}

namespace mage::draw {
	struct camera;

	struct renderable : entity::must_have_box {
		virtual ~renderable() {};

		virtual void draw(render_target& into) = 0;

		enum struct rounding_mode : uint8_t {
			PreserveSize,       // When drawing, keep the on-screen size from changing due to non-grid aligned positions.
			PreservePosition    // When drawing, keep the bounding box's edges as close to where they should be, even if this
								// would deform the shape.
		};

		virtual rounding_mode get_rounding_mode() const noexcept {
			return rounding_mode::PreservePosition;
		}

		// If false, this renderable will be skipped. Far more efficient than remove_renderable, but won't affect the bounding box
		// of the entity.
		bool enabled = true;

		// Sets the "height above the screen" of this renderable. Higher numbers have priority
		// over lower numbers
		int16_t height{};
	};

	struct renderer : entity::component {
		friend void draw_scene(canvas& target, const camera& camera, entity::scene& scene);

		void add_renderable(std::shared_ptr<renderable>&& r);
		void remove_renderable(const renderable *which);

		math::aabb get_bounding_box() const override;
		bool has_bounding_box() const override {return !pieces.empty();}

		void set_all_height(int16_t to) {
			for (auto& p : pieces) p->height = to;
		}
	protected:
		void on_attach() override {};
	private:
		std::list<std::shared_ptr<renderable>> pieces;
	};

	// Some basic renderers:
	struct fill_renderable : renderable {
		math::aabb box;
		character content;

		fill_renderable(const math::aabb& box, character c) : box(box), content(c) {}

		void draw(render_target &into) override {into.draw_texture_mapped(box, [&](auto){return content;});}
		math::aabb get_bounding_box() const override {return box;}
	};
};
