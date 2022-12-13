#pragma once

#include "mage/entity/events.h"
#include "mage/entity/volume.h"
#include "mage/event/handler.h"
#include <concepts>
#include <memory>
#include <stdexcept>

namespace mage::entity {
	// Forward declarations
	struct entity;

	// All components inherit from this.
	struct component : std::enable_shared_from_this<component>, may_have_box {
		virtual ~component() {};
		friend struct entity;

		component() {}
		component(const component&) = delete;
		component(component&&) = delete;
		component& operator=(const component&) = delete;
		component& operator=(component&&) = delete;

		entity * get_parent_entity() {
			return parent;
		}

		const entity * get_parent_entity() const {
			return parent;
		}
		
		bool has_bounding_box() const override {return false;}
		math::aabb get_bounding_box() const override {return {};}

	protected:
		virtual void on_attach() = 0;
	private:
		// Attach this component to a parent entity.
		void attach(entity * new_parent);

		entity * parent{};
	};

	template<typename T>
	concept is_component = std::derived_from<T, component>;

	// A basic component type which automatically subscribes to the parent's tick handler. Also contains a mechanism
	// for enabling/disabling the behaviour.
	struct behaviour : component, event::handler<evt::tick_event> {
		bool enabled() const {
			return p_enabled;
		}

		void set_enabled(bool x);
	protected:
		virtual void tick() = 0;

		virtual void on_enable() {};
		virtual void on_disable() {};

		void on_attach() override;
		void on(const evt::tick_event &e) override {if (p_enabled) tick();}
	private:
		bool p_enabled = true;
	};
}
