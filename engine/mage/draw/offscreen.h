#pragma once

#include "mage/entity/component.h"
#include "mage/event/source.h"

namespace mage::draw {
	struct despawn_if_offscreen : entity::behaviour, event::handler<event::empty_event>, event::handler<entity::evt::new_component_event> {
		struct params_t : data::params_base {
			int timeout = 10;
			int entire_tree = 0;

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_OPT_FIELD(timeout),
				POD_OPT_FIELD(entire_tree)
			);
		} params;

		despawn_if_offscreen() {}
		despawn_if_offscreen(int timeout, bool et=false) {params.timeout = timeout; params.entire_tree = et;}

		void on(const event::empty_event &e) override;
		void on(const entity::evt::new_component_event &e) override;
		using entity::behaviour::on;

		static std::shared_ptr<despawn_if_offscreen> create_from_params(const params_t& pms, data::serializer&) {
			auto res = std::make_shared<despawn_if_offscreen>();
			res->params = pms;
			return res;
		}
	protected:
		int remaining = -2;

		void on_attach() override;
		void tick() override;
	};
}
