#pragma once

#include "mage/draw/canvas.h"
#include "mage/draw/texture.h"
#include "mage/prefab/prefab.h"

namespace mage::prefab {
	// Creates a box, with optional collision and appearance.
	struct box : entity_factory {
		struct params_t : data::params_base {
			math::vec2 size;
			math::vec2 offset{}; // offset from entity origin of center of box.

			draw::character content;
			// or, provide a texture
			data::shared_ref<const draw::texture> from_tex;

			int16_t r_height{}; // Render layer
			int16_t c_height{}; // Collision layer
			int16_t c_depth{1};

			bool solid = true;
			bool visible = true;
			bool support_scale = false; // Whether or not to set the honors_transform flag on the created collider.

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(size),
				POD_FIELD(content),
				POD_OPT_FIELD(r_height),
				POD_OPT_FIELD(c_height),
				POD_OPT_FIELD(c_depth),
				POD_OPT_FIELD(solid),
				POD_OPT_FIELD(visible),
				POD_OPT_FIELD(offset),
				POD_OPT_FIELD(support_scale),
				POD_OPT_FIELD(from_tex)
			);
		};

		box(const params_t& pms, std::shared_ptr<const draw::texture> from_tex={}) : params(pms), from_tex(from_tex) {}
		static std::shared_ptr<box> create_from_params(const params_t& pms, data::serializer& s) {
			return std::make_shared<box>(pms, s.resolve_reference(pms.from_tex));
		}

		void build(std::shared_ptr<entity::entity> &on) const override;
	private:
		params_t params;
		std::shared_ptr<const draw::texture> from_tex;
	};

	// Creates a collidable with 4 colliders with a given size.
	struct border_collision : entity_factory {
		struct params_t : data::params_base {
			math::aabb around_box{};

			int16_t layer{-500};
			int16_t depth{1000};

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(around_box),
				POD_OPT_FIELD(layer),
				POD_OPT_FIELD(depth)
			);
		} params;

		border_collision(const params_t& pms) : params(pms) {}
		static std::shared_ptr<border_collision> create_from_params(const params_t& pms, data::serializer& s) {
			return std::make_shared<border_collision>(pms);
		}

		void build(std::shared_ptr<entity::entity> &on) const override;
	};

	// Creates point renderers to spell text in a level.
	struct visible_label : entity_factory {
		struct params_t : data::params_base {
			std::string text;
			double angle = 0;
			double spacing = 0.5;
			double box_size = 0.5;
			double line = 0;
			draw::character char_style{};

			int16_t r_height = 0;

			MAKE_POD_FRIEND_LOADER(params_t, 
				POD_FIELD(text),
				POD_OPT_FIELD(angle),
				POD_OPT_FIELD(spacing),
				POD_OPT_FIELD(box_size),
				POD_OPT_FIELD(char_style),
				POD_OPT_FIELD(r_height),
				POD_OPT_FIELD(line)
			);
		} params;

		visible_label(const params_t& pms) : params(pms) {}
		static std::shared_ptr<visible_label> create_from_params(const params_t& pms, data::serializer& s) {
			return std::make_shared<visible_label>(pms);
		}

		void build(std::shared_ptr<entity::entity> &on) const override;
	};
}
