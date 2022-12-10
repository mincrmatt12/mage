#pragma once

#include "mage/entity/system.h"
#include <mage/entity/scene.h>
#include <mage/prefab/prefab.h>
#include <mage/draw/camera.h>
#include <mage/ui/ui.h>
#include <mage/phys/motion.h>

namespace orber {
	using namespace mage::entity;
	namespace math = mage::math;

	// Fired when the level needs to restart (player death, level just started, etc.)
	struct level_restarted_event {};
	struct level_completed_event {};
	struct orb_collected_event {};

	struct level_data : game_system
	{
		level_data(const std::string& level_data_path, scene& parent);

		struct ldat {
			math::vec2 start_pos;
			double time_limit;
			std::string level_name;

			MAKE_POD_FRIEND_LOADER(ldat,
				POD_FIELD(start_pos),
				POD_FIELD(time_limit),
				POD_FIELD(level_name)
			);
		} data;

		void reset_level_state();

		mage::event::subscribable<level_restarted_event> level_restarted() {
			return events;
		}

		mage::event::subscribable<level_completed_event> level_completed() {
			return events;
		}

		mage::event::subscribable<orb_collected_event> orb_collected() {
			return events;
		}

		// Called by orb holders when an orb is collected.
		void on_orb_collected();

		void complete_level() {
			if (!objectives_satisfied()) return;
			events.fire(level_completed_event{});
		}

		int number_of_orbs_in_level() const {
			return orb_count;
		}

		int total_orbs_collected() const {
			return collected_orbs;
		}

		bool objectives_satisfied() const {
			return collected_orbs == orb_count;
		}
	private:
		int orb_count{};
		double time_elapsed{};
		int collected_orbs{};
		int bonus_orb{};

		mage::event::source<level_restarted_event, level_completed_event, orb_collected_event> events;
	};

	struct player_data : game_system,
		mage::event::handler<evt::killed_event>  // For keeping track of when the player dies
	{
		player_data(const std::string& player_prefab_path, const level_data& level_dat, scene& parent);

		void spawn_new_player();
		void draw_player_view(mage::ui::UI& ui);
		// Handles keyboard events to move the player around.
		void interact_player();

		void on(const evt::killed_event &e) override;

		mage::entity::entity * get_player() {
			return player_entity;
		}

	private:
		entity * player_entity{};
		mage::draw::local_camera * player_camera{};
		mage::phys::simulated_motion * player_motion{};
		std::shared_ptr<const mage::prefab::entity_factory> player_prefab;
		const level_data& ldat;
	};

	struct play_scene : scene, mage::event::handler<level_completed_event> {
		play_scene(const std::string& level_path);

		bool did_win() const {return level_won;};

		void on(const level_completed_event &e) override;
	protected:
		void loop() override;
		bool wants_to_exit() override {return level_won;}
	private:
		void load_level();
		void reset_level() {ldat->reset_level_state();};

		level_data * ldat;
		player_data * pdat;

		std::string level_path;

		bool level_won = false;
	};
};
