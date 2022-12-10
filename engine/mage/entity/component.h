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

		void attach(entity * new_parent);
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

		component& operator=(const component&) = default;
		component& operator=(component&&) = default;
	private:
		entity * parent{};
	};

	template<typename T>
	concept is_component = std::derived_from<T, component>;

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
