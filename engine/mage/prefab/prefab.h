#pragma once

#include "mage/entity/entity.h"
#include "mage/entity/scene.h"

namespace mage::prefab {
	struct entity_factory {
		virtual ~entity_factory() {};
		virtual void build(entity::entity * on) = 0;
	};

	// A prefab holds an entity factory + some overrides (TODO)
	struct prefab {
		std::vector<std::shared_ptr<entity_factory>> efs;
		std::vector<std::shared_ptr<entity::component>> added;
		// Transform of target entity.
		math::vec2 position{};
		math::vec2 scale{1};
		double angle{};
		// name
		std::string name{};

		struct params_t : data::params_base {
			std::vector<data::shared_ref<entity_factory>> steps;
			std::vector<data::shared_ref<entity::component>> add;
			math::vec2 position;
			math::vec2 scale{1};
			double angle{};
			std::string name{};

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(steps),
				POD_FIELD(position),
				POD_OPT_FIELD(scale),
				POD_OPT_FIELD(angle),
				POD_OPT_FIELD(add),
				POD_OPT_FIELD(name)
			);
		};
		static std::shared_ptr<prefab> create_from_params(const params_t& pms, data::serializer& s) {
			auto res = std::make_shared<prefab>();
			for (const auto& ef : pms.steps) res->efs.push_back(s.resolve_reference(ef));
			for (const auto& x : pms.add) res->added.push_back(s.resolve_reference(x));
			res->position = pms.position;
			res->scale = pms.scale;
			res->angle = pms.angle;
			res->name = pms.name;
			return res;
		}

		std::shared_ptr<entity::entity> load_into_scene(entity::scene& sc);
	};
};
