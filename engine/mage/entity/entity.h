#pragma once

#include "mage/entity/events.h"
#include "mage/entity/volume.h"
#include "mage/event/free.h"
#include "mage/event/source.h"
#include "mage/math/aabb.h"
#include "mage/math/mat.h"
#include "mage/math/vec.h"
#include <deque>
#include <mage/entity/component.h>
#include <set>
#include <type_traits>
#include <typeindex>
#include <vector>
#include <map>
#include <memory>
#include <mage/util/iters.h>

namespace mage::entity {
	struct scene;

	// This helper is used to encapsulate entity spawning/deletion without making entity a friend directly of scene.
	struct entity_collection {
		using handle_t = std::list<std::shared_ptr<entity>>::iterator;

	protected:
		std::list<std::shared_ptr<entity>> entities;
		std::deque<handle_t> killed_pending_cleanup;

		// Actually unreference and remove from the list any entities that have been killed. This is deferred to avoid modifying the list of entities
		// while it is being iterated over.
		void garbage_collect_entities() {
			while (!killed_pending_cleanup.empty()) {
				entities.erase(killed_pending_cleanup.front());
				killed_pending_cleanup.pop_front();
			}
		}

	public:
		// Actually spawn an entity into the entity collection, returning the handle that should be used to remove it.
		handle_t spawn(std::shared_ptr<entity>&& ent) {
			entities.push_front(ent);
			return entities.begin();
		}

		// Remove the given entity.
		void remove(handle_t it) {
			killed_pending_cleanup.push_back(it);
		}

		// This is public as entity gets a pointer to it.
		event::source<evt::del_component_event, evt::new_component_event, evt::spawned_event, evt::killed_event> events;

		event::subscribable<evt::del_component_event> component_removed() {
			return events;
		}
		event::subscribable<evt::new_component_event> component_added() {
			return events;
		}
		event::subscribable<evt::spawned_event> entity_added() {
			return events;
		}
		event::subscribable<evt::killed_event> entity_removed() {
			return events;
		}
	};

	struct entity final : std::enable_shared_from_this<entity>, must_have_box {
		entity() {}
		entity(const entity&) = delete;
		entity(entity&&) = delete;
		entity& operator=(const entity&) = delete;
		entity& operator=(entity&&) = delete;
		~entity();

		// Given some component type Component, return an arbitrary component of that type registered on this entity. If no such component exists,
		// throw an exception (range_error).
		template<is_component Component>
		Component * lookup_component() {
			return static_cast<Component *>(lookup_component(typeid(Component)));
		}
		template<is_component Component>
		const Component * lookup_component() const {
			return static_cast<const Component *>(lookup_component(typeid(Component)));
		}

		component * lookup_component(const std::type_info& component_type);
		const component * lookup_component(const std::type_info& component_type) const;

		template<is_component Component, typename Iter>
		struct lookup_components_result {
			struct wrapper_iter {
				using value_type = Component * const;
				using pointer = Component * const *;
				using reference = const Component *&;
				using iterator_category = typename std::iterator_traits<Iter>::iterator_category;
				using difference_type = typename std::iterator_traits<Iter>::difference_type;

				value_type operator*() const {return static_cast<value_type>(it->second.get());}
				value_type operator->() const {return operator*();}
				bool operator==(const wrapper_iter& other) const {
					return it == other.it;
				}

				wrapper_iter operator++(int) {
					auto c = *this;
					++it;
					return c;
				}
				wrapper_iter& operator++() {
					++it;
					return *this;
				}
			private:
				explicit wrapper_iter(Iter it) : it(it) {}
				friend lookup_components_result;

				Iter it;
			};

			auto begin() { return _begin; }
			auto end() { return _end; }

			bool empty() const {
				return _begin == _end;
			}

			operator bool() const {
				return !empty();
			}

		private:
			friend entity;
			lookup_components_result(const std::pair<Iter, Iter>& y) : _begin(y.first), _end(y.second) {}

			wrapper_iter _begin, _end;
		};

		// Find all components of the given type.
		auto lookup_components(const std::type_info& component_type) {
			return lookup_components_result<component, decltype(components)::iterator>(components.equal_range(component_type));
		}

		// Find all components of the given type.
		auto lookup_components(const std::type_info& component_type) const {
			return lookup_components_result<const component, decltype(components)::const_iterator>(components.equal_range(component_type));
		}

		// Find all components of the given type.
		template<is_component Component>
		auto lookup_components() {
			return lookup_components_result<Component, decltype(components)::iterator>(components.equal_range(typeid(Component)));
		}

		// Find all components of the given type.
		template<is_component Component>
		auto lookup_components() const {
			return lookup_components_result<const Component, decltype(components)::const_iterator>(components.equal_range(typeid(Component)));
		}

		// Count the nubmer of components of a given type.
		template<is_component Component>
		size_t component_count() const {
			return component_count(typeid(Component));
		}
		// Count the nubmer of components total.
		size_t component_count() const noexcept {
			return components.size();
		}
		// Count the nubmer of components of a given type.
		size_t component_count(const std::type_info& component_type) const {
			return components.count(component_type);
		}

		// Attach an already constructed component to this entity
		void attach_component(const std::shared_ptr<component>& new_component);
		// Emplace a new component onto this entity, constructing with the given arguments
		template<is_component Component, typename ...Args>
		Component * create_component(Args&& ...args) {
			auto new_comp = std::make_shared<Component>(args...);
			attach_component(std::static_pointer_cast<component>(new_comp));
			return new_comp.get();
		}

		// Get the transform from entity space to the next parent's local space.
		math::mat3 local_transform() const {
			return math::mat3::translate(transform.position) * math::mat3::scale(transform.scale) * math::mat3::rotate(transform.angle);
		}

		math::mat3 world_transform() const {
			if (parent.expired()) return local_transform();
			return get_parent()->world_transform() * local_transform();
		}

		// Vectors scaled by this (with w=0) will be rotated and scaled such that adding M*v to position() will cause world_position() to change by v
		math::mat3 world_position_transform() const {
			if (parent.expired()) return math::mat3{};
			else return get_parent()->world_transform();
		}

		// Compute the position of the entity in the world.
		math::vec2 world_position() const {
			return world_transform().translation();
		}

		math::aabb get_bounding_box() const override;

		// These are left as accessor methods because originally there were plans to make them emit events on change to support an efficient entity
		// spatial index, however the time never materialized.

		const math::vec2& position() const {
			return transform.position;
		}

		const math::vec2& scale() const {
			return transform.scale;
		}

		const double& angle() const {
			return transform.angle;
		}

		math::vec2& position() {
			return transform.position;
		}

		double& angle() {
			return transform.angle;
		}

		math::vec2& scale() {
			return transform.scale;
		}

		// Has this entity been killed yet?
		bool is_dead() const {
			return dead;
		}

		// Has this entity been spawned yet?
		bool is_spawned() const {
			return has_spawned;
		}

		// Is this entity spawned and not dead?
		bool is_alive() const {
			return !dead && has_spawned;
		}

		// SIGNALS

		// Fired every tick.
		event::subscribable<evt::tick_event> ticked() {
			return events;
		}

		// Fired when the entity is first placed into a scene. Occurs _after_ all children
		// are spawned if using spawn_tree.
		event::subscribable<evt::spawned_event> spawned() {
			return events;
		}

		// Fired when the entity is killed, before cleaning up any components. Children entities are killed
		// before their parent.
		event::subscribable<evt::killed_event> killed() {
			return events;
		}

		// Fired when a new component is attached to the entity.
		event::subscribable<evt::new_component_event> component_added() {
			return events;
		}

		// Fired when a component is removed from the entity. This only occurs when an entity is killed.
		event::subscribable<evt::del_component_event> component_removed() {
			return events;
		}

		// Tick this entity.
		void tick() {
			events.fire(evt::tick_event{});
		}

		// Kill this entity. Acts idempotently, i.e. it can be called multiple times and only one killed event will occur.
		void kill();

		// These helpers are used by the public entry points in scene to actually emit the spawned events.
		// They take the entity_collection parameter which is meant to be hidden inside a scene by non-public inheritance.
		void spawn(scene *sc, entity_collection *ec);
		void spawn_tree(scene *sc, entity_collection *ec);

		// HELPERS

		// Run the given function exactly once, either immediately if the entity has already spawned, or once the entity is spawned.
		template<typename Func>
			requires std::is_invocable_v<Func, entity *>
		void run_once_spawned(Func&& func) {
			if (is_spawned()) std::forward<Func>(func)(this);
			else {
				std::function<void (entity *)> tgt = std::forward<Func>(func);
				spawned().register_handler(static_cast<event::handler<evt::spawned_event >&>(*event::make_one_time_handler<evt::spawned_event>(
					[tgt, this](const auto&){tgt(this);}
				)));
			}
		}

		// Get a pointer to the parent entity if present.
		const entity * get_parent() const {
			return parent.lock().get();
		}

		// Get a pointer to the parent entity if present.
		entity * get_parent() {
			return parent.lock().get();
		}

		// Get a pointer to the parent scene if spawned.
		const scene * get_scene() const {
			return scene;
		}

		// Get a pointer to the parent scene if spawned.
		scene * get_scene() {
			return scene;
		}

		// This field is entirely unused by the core engine but can be used for debugging.
		std::string name;

		// SERIALIZER
		struct params_t : data::params_base {
			// entity name
			std::string name{};
			// transform
			math::vec2 position{};
			math::vec2 scale{1};
			double     angle{0};
			// children
			std::vector<data::shared_ref<entity>> children;
			std::vector<data::shared_ref<component>> components;
			
			MAKE_POD_FRIEND_LOADER(params_t,
				POD_OPT_FIELD(name),
				POD_OPT_FIELD(angle),
				POD_OPT_FIELD(scale),
				POD_OPT_FIELD(children),
				POD_OPT_FIELD(position),
				POD_FIELD(components)
			);
		};

		static std::shared_ptr<entity> create_from_params(const params_t& pms, data::serializer& s) {
			auto res = std::make_shared<entity>();
			res->name = pms.name;
			res->transform.position = pms.position;
			res->transform.angle = pms.angle;
			res->transform.scale = pms.scale;
			for (const auto& chld : pms.children) {
				s.resolve_reference(chld)->set_parent(res.get());
			}
			for (const auto& comp : pms.components) {
				res->attach_component(s.resolve_reference(comp));
			}
			return res;
		}

		// Change the parent of this entity to the new_parent.
		void set_parent(entity *new_parent);

		// Return a set of all child entities.
		auto get_children() const {
			return util::subrange(children.begin(), children.end());
		}
	private:
		std::multimap<std::type_index, std::shared_ptr<component>> components{};
		std::set<std::shared_ptr<entity>> children;
		std::weak_ptr<entity> parent{};
		scene  * scene{};
		entity_collection * ec{};
		entity_collection::handle_t our_handle;

		bool dead = false;
		bool has_spawned = false;

		event::source<evt::tick_event, evt::new_component_event, evt::del_component_event, evt::spawned_event, evt::killed_event> events;

		struct {
			math::vec2 position{};
			math::vec2 scale{1};
			double angle{};
		} transform;
	};
}
