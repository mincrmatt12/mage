#pragma once

#include <typeindex>
#include <map>
#include <memory>
#include <concepts>

namespace mage::entity {
	struct scene;

	struct game_system {
		virtual ~game_system() {};
		game_system(scene& parent) : parent(parent) {}

	protected:
		virtual void on_attach() = 0;

		scene& parent;
	};
}
