#pragma once

#include "mage/entity/entity.h"
#include "mage/entity/scene.h"

namespace mage::prefab {
	struct entity_factory {
		virtual ~entity_factory() {};

		// If supports_layering is false, the entity_factory will create the entity itself (whereas
		// if it is true, a new entity will be sent to it)
		virtual bool supports_layering() const {return true;}
		virtual void build(std::shared_ptr<entity::entity> &on) const = 0;

		std::shared_ptr<entity::entity> complete_build() const {
			std::shared_ptr<entity::entity> res;
			if (supports_layering()) res = std::make_shared<entity::entity>();
			build(res);
			return res;
		}
	};
};
