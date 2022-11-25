#pragma once

#include "mage/math/mat.h"
#include <mage/entity/component.h>
#include <typeindex>
#include <vector>
#include <map>
#include <memory>

namespace mage::entity {
	struct entity final {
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

		template<is_component Component>
		size_t component_count() const {
			return component_count(typeid(Component));
		}
		size_t component_count() const noexcept {
			return components.size();
		}
		size_t component_count(const std::type_info& component_type) const {
			return components.count(component_type);
		}

		// Attach a new component to this entity
		void attach_component(const std::shared_ptr<component>& new_component);
		// Emplace a new component onto this entity, constructing with the given arguments
		template<is_component Component, typename ...Args>
		Component * create_component(Args&& ...args) {
			auto new_comp = std::make_shared<Component>(args...);
			attach_component(std::static_pointer_cast<component>(new_comp));
			return new_comp.get();
		}

		// Remove a component from this entity (TODO)

	protected:
		std::multimap<std::type_index, std::shared_ptr<component>> components{};
		std::vector<std::weak_ptr<entity>> children;
		std::weak_ptr<entity> parent;

		math::mat3 transform;
	};
}
