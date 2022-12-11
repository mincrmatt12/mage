#pragma once

#include "mage/draw/texture.h"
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

	protected:
		struct base_params_t {
			bool enabled = true;
			int16_t height{};

			MAKE_POD_FRIEND_LOADER(base_params_t, POD_OPT_FIELD(enabled), POD_OPT_FIELD(height));
		};

		void update_with_parms(const base_params_t& bpt) {
			enabled = bpt.enabled;
			height = bpt.height;
		}
	};

	struct renderer : entity::component {
		friend math::mat3 draw_scene(canvas& target, const camera& camera, entity::scene& scene, bool);

		void add_renderable(std::shared_ptr<renderable>&& r);
		void remove_renderable(const renderable *which);

		math::aabb get_bounding_box() const override;
		bool has_bounding_box() const override {return !pieces.empty();}

		void set_all_height(int16_t to) {
			for (auto& p : pieces) p->height = to;
		}

		// SERIALIZER

		struct params_t : data::params_base {
			std::vector<data::shared_ref<renderable>> pieces;

			MAKE_POD_FRIEND_LOADER(params_t, POD_FIELD(pieces));
		};

		static std::shared_ptr<renderer> create_from_params(const params_t& pms, data::serializer& s) {
			auto res = std::make_shared<renderer>();
			for (const auto& pc : pms.pieces) res->add_renderable(s.resolve_reference(pc));
			return res;
		}

		event::subscribable<event::empty_event> rendered() {return events;}
	protected:
		void on_attach() override {};
	private:
		std::list<std::shared_ptr<renderable>> pieces;
		event::source<event::empty_event> events;
	};

	// Some basic renderers:
	struct fill_renderable : renderable {
		struct params_t : data::params_base {
			math::aabb box;
			character content;

			renderable::base_params_t base{};

			MAKE_POD_FRIEND_LOADER(params_t, POD_FIELD(box), POD_FIELD(content), POD_OPT_FIELD(base));

			params_t() {}
			params_t(const math::aabb& box, character c) : box(box), content(c) {}
		} params;

		fill_renderable() {}
		fill_renderable(const math::aabb& box, character c) : params(box, c) {}
		static std::shared_ptr<fill_renderable> create_from_params(const params_t& pms, data::serializer &s) {
			auto res = std::make_shared<fill_renderable>(pms.box, pms.content);
			res->update_with_parms(pms.base);
			return res;
		}

		void draw(render_target &into) override {into.draw_texture_mapped(params.box, [&](auto){return params.content;});}
		math::aabb get_bounding_box() const override {return params.box;}
	};

	struct texture_renderable : renderable {
		math::aabb box;
		std::shared_ptr<const texture> texture;

		struct params_t : data::params_base {
			math::aabb box;
			data::shared_ref<const struct texture> tex;

			renderable::base_params_t base{};

			MAKE_POD_FRIEND_LOADER(params_t, POD_FIELD(box), POD_FIELD(tex), POD_OPT_FIELD(base));
		};

		texture_renderable(const math::aabb& box, const std::shared_ptr<const struct texture>& t) : box(box), texture(t) {};
		static std::shared_ptr<texture_renderable> create_from_params(const params_t& pms, data::serializer &s) {
			auto res = std::make_shared<texture_renderable>(pms.box, s.resolve_reference(pms.tex));
			res->update_with_parms(pms.base);
			return res;
		}

		void draw(render_target& into) override;
		math::aabb get_bounding_box() const override {return box;}
	};
};
