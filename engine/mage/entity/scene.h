#pragma once

#include "system.h"
#include "entity.h"
#include <deque>
#include <vector>

#include <mage/math/aabb.h>

namespace mage::entity {
	struct scene : private entity_collection {
		void run();

		static scene& get_active_scene() {
			return *active_scene;
		}

		template<std::derived_from<game_system> System>
		System& lookup_system() {
			return static_cast<System &>(*(systems.at(typeid(System))));
		}

		// Returns an iterable of all entities in the level.
		auto get_entities() const {
			return util::subrange(entities.begin(), entities.end());
		}
		// Finds all entities in a given box.
		std::vector<entity *> get_entities_in_box(const math::aabb& box);
		std::vector<const entity *> get_entities_in_box(const math::aabb& box) const;
		// Finds all entities in a given box which have a certain component type. There is no helper
		// for just finding all entities with a certain component type as that is no more efficient than just filtering
		// the result of get_entities()
		std::vector<entity *> get_entities_in_box(const math::aabb& box, const std::type_info& component_kind);
		std::vector<const entity *> get_entities_in_box(const math::aabb& box, const std::type_info& component_kind) const;
		// Finds all entities in a given box which have a certain component type. There is no helper
		// for just finding all entities with a certain component type as that is no more efficient than just filtering
		// the result of get_entities()
		template<is_component T>
		std::vector<entity *> get_entities_in_box(const math::aabb& box) {return get_entities_in_box(box, typeid(T));}
		template<is_component T>
		std::vector<const entity *> get_entities_in_box(const math::aabb& box) const {return get_entities_in_box(box, typeid(T));}

		// Spawn the given entity in the scene
		void spawn(const std::shared_ptr<entity> &entity) {
			entity->spawn(this, this);
		}
		// Spawn the given entity in the scene as well as all of its children.
		void spawn_tree(const std::shared_ptr<entity> &entities) {
			entities->spawn_tree(this, this);
		}

		ssize_t ticks_since_start() {
			return ticks;
		}

		double seconds_since_start() {
			return rtime;
		}

		event::subscribable<evt::tick_event> ticked() {return events;}

		using entity_collection::component_added;
		using entity_collection::component_removed;
		using entity_collection::entity_added;
		using entity_collection::entity_removed;

	protected:
		using entity_collection::garbage_collect_entities;

		template<std::derived_from<game_system> System, typename ...Args>
		System& attach_system(Args&& ...args) {
			if (systems.contains(typeid(System))) throw std::range_error("duplicate system");
			return static_cast<System&>(*(systems[typeid(System)] = std::make_unique<System>(std::forward<Args>(args)...)));
		}

		// Called every tick as part of the main tick generator loop -- should use UI instance to dispatch
		// and draw all on-screen stuff / send input along.
		virtual void loop() = 0;
		// If this returns true, run() will return.
		virtual bool wants_to_exit() {return false;}
		// When a child scene started by start_child_scene finishes execution this hook will be called. 
		virtual void on_child_exited() {}

		// If set to false, entities will not be ticked. Tick events (global ones) are still generated,
		// but for the most part the game will be paused.
		bool ticking_entities = true;

		// Queue a given child scene after loop() returns.
		void start_child_scene(const std::shared_ptr<scene> &chld) {
			if (child_scene) throw std::runtime_error("already running child");
			child_scene = chld;
		}

	private:
		std::map<std::type_index, std::unique_ptr<game_system>> systems;

		static scene * active_scene;

		event::source<evt::tick_event> events;

		size_t ticks{};
		double rtime{};

		std::shared_ptr<scene> child_scene{};
	};
}
