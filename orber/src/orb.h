#pragma once

#include <mage/entity/component.h>
#include <mage/collide/trigger.h>
#include "playscene.h"

namespace orber {
	struct orb : mage::entity::behaviour, mage::event::handler<mage::collide::trigger_event> {
		using behaviour::on;
		void on(const mage::collide::trigger_event &e) override;

		orb(mage::collide::trigger& trigger);

		struct params_t : mage::data::params_base {
			mage::data::shared_ref<mage::collide::trigger> detector;

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(detector)
			);
		};
		static std::shared_ptr<orb> create_from_params(const params_t&x, mage::data::serializer&s) {
			return std::make_shared<orb>(*s.resolve_reference(x.detector));
		}

	protected:
		void tick() override;
	};

	struct orb_location : mage::entity::component, mage::event::handler<level_restarted_event> {
		constexpr static inline auto orb_pfb = "pfb/orbt.prefab";
		
		void on(const level_restarted_event &e) override;

		using params_t = mage::data::empty_params;
		static std::shared_ptr<orb_location> create_from_params(const params_t&, mage::data::serializer&) {
			return std::make_shared<orb_location>();
		}
	protected:
		std::weak_ptr<entity> the_orb;

		void on_attach() override;
	};
}
