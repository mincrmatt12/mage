#pragma once

#include "mage/entity/component.h"
#include "mage/event/source.h"

namespace mage::draw {
	struct despawn_if_offscreen : entity::behaviour, event::handler<event::empty_event>, event::handler<entity::evt::new_component_event> {
		int timeout = 10;

		despawn_if_offscreen() {}
		despawn_if_offscreen(int timeout) : timeout(timeout) {}

		void on(const event::empty_event &e) override;
		void on(const entity::evt::new_component_event &e) override;
		using entity::behaviour::on;

		using params_t = data::wrapper_params<int>;
		static std::shared_ptr<despawn_if_offscreen> create_from_params(const params_t& pms, data::serializer&) {
			auto res = std::make_shared<despawn_if_offscreen>();
			res->timeout = pms.data;
			return res;
		}
	protected:
		int remaining = -2;

		void on_attach() override;
		void tick() override;
	};
}
