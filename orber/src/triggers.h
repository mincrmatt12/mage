#pragma once

#include "mage/collide/trigger.h"
#include "mage/entity/component.h"

namespace orber {
	struct level_end_trigger : mage::entity::component, mage::event::handler<mage::collide::trigger_event> {
		void on(const mage::collide::trigger_event &e) override;

		level_end_trigger(mage::collide::trigger& trigger);

		struct params_t : mage::data::params_base {
			mage::data::shared_ref<mage::collide::trigger> detector;

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(detector)
			);
		};
		static std::shared_ptr<level_end_trigger> create_from_params(const params_t&x, mage::data::serializer&s) {
			return std::make_shared<level_end_trigger>(*s.resolve_reference(x.detector));
		}

	protected:
		void on_attach() override {};
	};

	struct squished_trigger : mage::entity::component, mage::event::handler<mage::collide::trigger_event> {
		void on(const mage::collide::trigger_event &e) override;

		squished_trigger(mage::collide::trigger& trigger);

		struct params_t : mage::data::params_base {
			mage::data::shared_ref<mage::collide::trigger> detector;

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(detector)
			);
		};
		static std::shared_ptr<squished_trigger> create_from_params(const params_t&x, mage::data::serializer&s) {
			return std::make_shared<squished_trigger>(*s.resolve_reference(x.detector));
		}

	protected:
		void on_attach() override {};
	};
};
