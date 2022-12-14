#pragma once

#include "mage/collide/trigger.h"
#include "mage/entity/component.h"
#include "playscene.h"

namespace bouncer {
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

	struct linked_button_door : mage::entity::behaviour, 
								mage::event::handler<level_restarted_event> {
		struct params_t : mage::data::params_base {
			mage::data::weak_ref<mage::collide::trigger> detector; 
			mage::data::shared_ref<const mage::prefab::entity_factory> door;

			bool sticky = true;
			bool inverted = false;

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(detector),
				POD_FIELD(door),

				POD_OPT_FIELD(sticky),
				POD_OPT_FIELD(inverted)
			);
		};

		static std::shared_ptr<linked_button_door> create_from_params(const params_t&, mage::data::serializer&);

		void on(const level_restarted_event &e) override;
		using behaviour::on;
	protected:
		void tick() override;
		void on_attach() override;
	private:
		std::shared_ptr<const mage::prefab::entity_factory> door;
		std::weak_ptr<mage::entity::entity> spawned;
		std::weak_ptr<mage::collide::trigger> observing;

		void update_state(bool present);

		bool sticky = true;
		bool inverted = false;
	};

	struct respawner : mage::entity::component, mage::event::handler<level_restarted_event> {
		respawner(const std::shared_ptr<const mage::prefab::entity_factory>& pfb) : pfb(pfb) {}
		
		void on(const level_restarted_event &e) override;

		using params_t = mage::data::wrapper_params<mage::data::shared_ref<const mage::prefab::entity_factory>>;
		static std::shared_ptr<respawner> create_from_params(const params_t&x, mage::data::serializer&s) {
			return std::make_shared<respawner>(s.resolve_reference(x));
		}
	private:
		std::weak_ptr<entity> current;
		std::shared_ptr<const mage::prefab::entity_factory> pfb;

	protected:
		void on_attach() override;
	};

	struct spawner : mage::entity::behaviour {
		spawner(const std::shared_ptr<const mage::prefab::entity_factory>& pfb) : pfb(pfb) {set_enabled(false);}
		
		using params_t = mage::data::wrapper_params<mage::data::shared_ref<const mage::prefab::entity_factory>>;
		static std::shared_ptr<spawner> create_from_params(const params_t&x, mage::data::serializer&s) {
			return std::make_shared<spawner>(s.resolve_reference(x));
		}
	private:
		std::shared_ptr<const mage::prefab::entity_factory> pfb;

	protected:
		void tick() override {};
		void on_enable() override;
	};
};
