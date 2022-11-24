#pragma once

#include <mage/entity/component.h>
#include <mage/data/format.h>

namespace mage::draw {
	struct renderable {
		virtual ~renderable();

		virtual void draw();
	};

	struct renderer : entity::component {

	private:
		std::vector<std::shared_ptr<renderable>> pieces;
	};
};
