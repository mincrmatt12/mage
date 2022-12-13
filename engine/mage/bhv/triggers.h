#pragma once

#include "mage/collide/trigger.h"
#include "mage/entity/component.h"
namespace mage::bhv {
	struct linked_trigger : mage::entity::behaviour {
		struct params_t : data::params_base {
			std::vector<data::weak_ref<mage::collide::trigger>> observing;

			std::vector<data::weak_ref<mage::entity::behaviour>> enable_present;
			std::vector<data::weak_ref<mage::entity::behaviour>> enable_absent;

			// If set, the linked_trigger will act as if there is nothing in its observing triggers
			// if it is disabled.
			bool recursive_enable = false;

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(observing),
				POD_OPT_FIELD(enable_present),
				POD_OPT_FIELD(enable_absent),
				POD_OPT_FIELD(recursive_enable)
			);
		};

		void observe(mage::collide::trigger& t) {
			observing.push_back(std::static_pointer_cast<mage::collide::trigger>(t.shared_from_this()));
		}

		void when_present(mage::entity::behaviour& b) {
			enable_present.push_back(std::static_pointer_cast<mage::entity::behaviour>(b.shared_from_this()));
		}

		void when_absent(mage::entity::behaviour& b) {
			enable_absent.push_back(std::static_pointer_cast<mage::entity::behaviour>(b.shared_from_this()));
		}

		static std::shared_ptr<linked_trigger> create_from_params(const params_t& pms, data::serializer& s) {
			auto res = std::make_shared<linked_trigger>();
			for (auto &x : pms.observing) res->observing.push_back(s.resolve_reference(x));
			for (auto &x : pms.enable_present) res->enable_present.push_back(s.resolve_reference(x));
			for (auto &x : pms.enable_absent) res->enable_absent.push_back(s.resolve_reference(x));
			res->recursive_enable = pms.recursive_enable;
			return res;
		}

		bool recursive_enable = false;
	protected:
		void on_disable() override;
		void tick() override;
	private:
		void update(bool state);

		std::vector<std::weak_ptr<mage::collide::trigger>> observing;
		std::vector<std::weak_ptr<mage::entity::behaviour>> enable_present;
		std::vector<std::weak_ptr<mage::entity::behaviour>> enable_absent;
	};
}
