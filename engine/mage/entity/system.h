#pragma once

#include <typeindex>
#include <map>
#include <memory>
#include <concepts>

namespace mage::entity {
	struct base_scene;

	struct game_system {
		virtual ~game_system() {};
		game_system(base_scene& parent) : parent(parent) {}

	protected:
		virtual void on_attach() = 0;

		base_scene& parent;
	};
}
