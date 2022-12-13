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

	// Something that can be drawn to the screen.
	struct renderable : entity::must_have_box {
		virtual ~renderable() {};

		virtual void draw(render_target& into) = 0;

		// If false, this renderable will be skipped. Far more efficient than remove_renderable, but won't affect the bounding box
		// of the entity.
		bool enabled = true;

		// Sets the "height above the screen" of this renderable. Higher numbers have priority
		// over lower numbers
		int16_t height{};

	protected:
		// Intended to be used in derived classes's parameter objects to set the fields of the base.
		struct base_params_t {
			bool enabled = true;
			int16_t height{};

			MAKE_POD_FRIEND_LOADER(base_params_t, POD_OPT_FIELD(enabled), POD_OPT_FIELD(height));
		};

		// Updates the instance with base_params_t.
		void update_with_parms(const base_params_t& bpt) {
			enabled = bpt.enabled;
			height = bpt.height;
		}
	};

	// Declares that an entity has some visual appearance made of renderables.
	struct renderer : entity::component {
		// Add a renderable to the renderer.
		void add_renderable(std::shared_ptr<renderable>&& r);

		math::aabb get_bounding_box() const override;
		bool has_bounding_box() const override {return !pieces.empty();}

		// Set the height of all renderables contained in this renderer.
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

		// Fired by fire_rendered(), which is called by the engine every time a renderer appears on screen.
		event::subscribable<event::empty_event> rendered() {return events;}

		// Iterate over all the renderables in this renderer.
		auto get_pieces() const {
			return util::subrange(pieces.begin(), pieces.end());
		}

		void fire_rendered() {
			events.fire(event::empty_event{});
		}
	protected:
		void on_attach() override {};
	private:
		std::list<std::shared_ptr<renderable>> pieces;
		event::source<event::empty_event> events;
	};

	// Some basic renderers:
	
	// Renderer which fills a box with a single character.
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

	// Renderer which fills a box with a texture.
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

	// Renderer which draws a single character wherever the center of its box is.
	struct point_renderable : renderable {
		struct params_t : data::params_base {
			math::aabb box;
			character content;

			renderable::base_params_t base{};

			MAKE_POD_FRIEND_LOADER(params_t, POD_FIELD(box), POD_FIELD(content), POD_OPT_FIELD(base));

			params_t() {}
			params_t(const math::aabb& box, character c) : box(box), content(c) {}
		} params;

		point_renderable() {}
		point_renderable(const math::aabb& box, character c) : params(box, c) {}
		static std::shared_ptr<point_renderable> create_from_params(const params_t& pms, data::serializer &s) {
			auto res = std::make_shared<point_renderable>(pms.box, pms.content);
			res->update_with_parms(pms.base);
			return res;
		}

		void draw(render_target &into) override;
		math::aabb get_bounding_box() const override {return params.box;}
	};
};
