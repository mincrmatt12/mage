#pragma once

#include "system.h"
#include "entity.h"
#include <vector>

#include <mage/math/aabb.h>

namespace mage::entity {
	struct scene {
		void run();

		static scene& get_active_scene() {
			return *active_scene;
		}

		template<std::derived_from<game_system> System>
		game_system& lookup_system() {
			return *(systems.at(typeid(System)));
		}

		std::vector<entity *> get_entities_in_box(const math::aabb& box);
		void spawn(std::shared_ptr<entity> &&entity) {
			entities.push_back(std::move(entity));
			entities.back()->spawn(this);
		}

		size_t ticks_since_start() {
			return ticks;
		}

	protected:
		template<std::derived_from<game_system> System, typename ...Args>
		game_system& attach_system(Args&& ...args) {
			if (systems.contains(typeid(System))) throw std::range_error("duplicate system");
			return *(systems[typeid(System)] = std::make_unique<System>(std::forward<Args>(args)...));
		}

		// Called every tick as part of the main tick generator loop -- should use UI instance to dispatch
		// and draw all on-screen stuff / send input along.
		virtual void loop() = 0;

	private:
		std::map<std::type_index, std::unique_ptr<game_system>> systems;
		std::vector<std::shared_ptr<entity>> entities;

		static scene * active_scene;

		size_t ticks{};
	};
}
