#pragma once

#include "mage/draw/canvas.h"
#include "mage/prefab/prefab.h"

namespace mage::prefab {
	struct box : entity_factory {
		struct params_t : data::params_base {
			math::vec2 size;
			math::vec2 offset{};
			draw::character content;

			int16_t r_height{};
			int16_t c_height{};

			bool solid = true;

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(size),
				POD_FIELD(content),
				POD_OPT_FIELD(r_height),
				POD_OPT_FIELD(c_height),
				POD_OPT_FIELD(solid),
				POD_OPT_FIELD(offset)
			);
		} params;

		box(const params_t& pms) : params(pms) {}
		static std::shared_ptr<box> create_from_params(const params_t& pms, data::serializer&) {
			return std::make_shared<box>(pms);
		}

		void build(std::shared_ptr<entity::entity> &on) const override;
	};
}
