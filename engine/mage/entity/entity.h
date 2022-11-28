#pragma once

#include "mage/math/aabb.h"
#include "mage/math/mat.h"
#include "mage/math/vec.h"
#include <mage/entity/component.h>
#include <typeindex>
#include <vector>
#include <map>
#include <memory>

namespace mage::entity {
	struct affects_bounding_box : facet_base {
		virtual bool       has_bounding_box() const = 0;
		virtual math::aabb get_bounding_box() const = 0;
	};

	struct entity final : std::enable_shared_from_this<entity> {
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

		// Lookup a component by facet (TODO)
		template<typename Facet>
		std::vector<Facet *> facets_implementing() {
			std::vector<Facet *> result;
			for (auto &[_, v] : components) {
				if (auto r = v->lookup_facet<Facet>()) result.push_back(r);
			}
			return result;
		}

		math::mat3 local_transform() const {
			return math::mat3::translate(transform.position) * math::mat3::scale(transform.scale) * math::mat3::rotate(transform.angle);
		}

		math::mat3 world_transform() const {
			auto p = parent.lock();
			if (!p) return local_transform();
			return p->world_transform() * local_transform();
		}

		math::vec2 world_position() const {
			return world_transform().translation();
		}

		math::aabb get_bounding_box() const {
			math::aabb box; bool f = false;
			for (const auto& [_, v] : components) {
				if (auto r = v->lookup_facet<affects_bounding_box>()) {
					if (!f) {
						f = true;
						box = r->get_bounding_box();
					}
					else box.enlarge_to_contain(r->get_bounding_box());
				}
			}
			return box;
		}

	protected:
		std::multimap<std::type_index, std::shared_ptr<component>> components{};
		std::vector<std::weak_ptr<entity>> children;
		std::weak_ptr<entity> parent;

		struct {
			math::vec2 position{};
			math::vec2 scale{1};
			double angle{};
		} transform;
	};
}
