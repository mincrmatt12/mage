#pragma once

namespace mage::entity {
	struct entity;
	struct component;
}

namespace mage::entity::evt {
	struct tick_event {}; // Tick events are empty.

	struct entity_event {
		entity * ent;
	};

	struct component_event {
		component * ent;
	};

	struct spawned_event : entity_event {};
	struct killed_event : entity_event {};

	struct new_component_event : component_event {};
	struct del_component_event : component_event {};
};
