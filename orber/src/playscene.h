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
	struct level_restarted_event {
		enum reason {
			ReasonStart,
			ReasonDeath,
			ReasonDbg
		} rsn = ReasonStart;
	};
	struct level_completed_event {};
	struct orb_collected_event {};
	struct player_died_event {
		enum reason {
			ReasonHazard,
			ReasonTime
		} rsn = ReasonHazard;

		const char * death_message() const {
			switch (rsn) {
				case ReasonHazard: return "You died!";
				case ReasonTime: return "Out of time!";
			}
		}
	};

	struct level_data : game_system
	{
		level_data(const std::string& level_data_path, scene& parent);

		struct ldat {
			math::vec2 start_pos;
			double start_ang{};
			double time_limit;
			std::string level_name;

			MAKE_POD_FRIEND_LOADER(ldat,
				POD_FIELD(start_pos),
				POD_OPT_FIELD(start_ang),
				POD_FIELD(time_limit),
				POD_FIELD(level_name)
			);
		} data;

		void reset_level_state(level_restarted_event::reason rsn=level_restarted_event::ReasonStart);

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
			if (!objectives_satisfied()) {
				pending_tried_to_complete = true;
				return;
			}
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

		bool tried_to_complete_early() {
			return std::exchange(pending_tried_to_complete, false);
		}
	private:
		int orb_count{};
		int collected_orbs{};
		int bonus_orb{};
		bool pending_tried_to_complete = false;

		mage::event::source<level_restarted_event, level_completed_event, orb_collected_event> events;
	};

	struct player_data : game_system,
		mage::event::handler<evt::killed_event>  // For keeping track of when the player dies
	{
		player_data(const std::string& player_prefab_path, const level_data& level_dat, scene& parent);

		void spawn_new_player(bool kill_existing=false);
		void draw_player_view(mage::ui::UI& ui);
		// Handles keyboard events to move the player around.
		void interact_player();
		void tick_timer();

		void on(const evt::killed_event &e) override;

		mage::entity::entity * get_player() {
			return player_entity;
		}

		// returns whether or not player is invulnerable
		bool damage_player(int for_points, bool instakill);

		int player_health() {
			return health;
		}

		double time_taken() {
			return time_elapsed;
		}

		mage::event::subscribable<player_died_event> player_died() {return events;}
	private:
		void kill_the_player(player_died_event::reason rsn=player_died_event::ReasonHazard);

		entity * player_entity{};
		mage::draw::local_camera * player_camera{};
		mage::draw::camera last_known_camera{};
		mage::phys::simulated_motion * player_motion{};
		std::shared_ptr<const mage::prefab::entity_factory> player_prefab;
		mage::event::source<player_died_event> events;

		const level_data& ldat;

		// Player health / stats
		int health{};

		// Invulnerability timer
		double will_be_vulnerable_at = 0;
		double time_elapsed{};
	};

	struct play_scene : scene, mage::event::handler<level_completed_event>, mage::event::handler<player_died_event> {
		play_scene(const std::string& level_path);

		bool did_win() const {return level_won;};

		void on(const level_completed_event &e) override;
		void on(const player_died_event &e) override;
	protected:
		void loop() override;
		bool wants_to_exit() override {return level_won || level_exited;}
	private:
		void load_level();
		void try_dbg_reload_level();

		level_data * ldat;
		player_data * pdat;

		std::string level_path;

		enum state_t {
			StatePlaying, // Game is playing
			StatePaused,  // Game is paused
			StateDead,    // Game is showing "you died" screen
			StateFinished,// Game is showing finished screen.

			// debug states

			StateLevelFailedToLoad // Game is showing an error message
		} state = StatePlaying;

		bool level_won = false, level_exited = false;
		const char * death_message = "";

		std::string last_error_message;
	};
};
