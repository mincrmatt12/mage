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

	struct respawner : mage::entity::component, mage::event::handler<level_restarted_event> {
		respawner(const std::shared_ptr<const mage::prefab::entity_factory>& pfb) : pfb(pfb) {}
		
		void on(const level_restarted_event &e) override;

		using params_t = mage::data::wrapper_params<mage::data::shared_ref<const mage::prefab::entity_factory>>;
		static std::shared_ptr<respawner> create_from_params(const params_t&x, mage::data::serializer&s) {
			return std::make_shared<respawner>(s.resolve_reference(x));
		}
	private:
		std::weak_ptr<entity> the_orb;
		std::shared_ptr<const mage::prefab::entity_factory> pfb;

	protected:
		void on_attach() override;
	};
}
