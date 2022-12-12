#pragma once

#include "mage/entity/system.h"
#include <mage/entity/scene.h>
#include <mage/prefab/prefab.h>
#include <mage/draw/camera.h>
#include <mage/ui/ui.h>
#include <mage/phys/motion.h>

namespace bouncer {
	using namespace mage::entity;
	namespace math = mage::math;

	struct level_completed_event {};
	struct level_restarted_event {
		enum reason {
			ReasonStart,
			ReasonDeath,
			ReasonDbg
		} rsn = ReasonStart;
	};
	struct level_failed_event {
		enum reason {
			ReasonHitDeathTrigger,
			ReasonFiredAtDeath
		} rsn;

		const auto get_message() const {
			switch (rsn) {
				case ReasonHitDeathTrigger: return "You walked into a death block.";
				case ReasonFiredAtDeath: return "You fired a teleball at a trap.";
			}
		}
	};

	struct level_data : game_system {
		level_data(const std::string& data_path, scene& parent);

		struct ldat {
			math::vec2 start_pos;
			std::string level_name;

			int par_moves;
			int max_moves;

			math::aabb camera_view_box;

			MAKE_POD_FRIEND_LOADER(ldat,
				POD_FIELD(start_pos),
				POD_FIELD(par_moves),
				POD_FIELD(max_moves),
				POD_FIELD(level_name),
				POD_FIELD(camera_view_box)
			);
		};

		void reset_level_state() {events.fire(level_restarted_event{});}
		void create_borders();
		void draw_level_view(mage::ui::UI& ui);

		const ldat& ldata() const {
			return data;
		}

		mage::event::subscribable<level_restarted_event> level_restarted() {
			return events;
		}

	private:
		mage::draw::camera camera{};
		mage::event::source<level_restarted_event> events;
		ldat data;
	};

	struct player_data : game_system,
		mage::event::handler<evt::killed_event>  // For keeping track of when the player dies
	{
		constexpr static inline auto player_prefab_path = "pfb/player.prefab";

		player_data(const level_data& level_dat, scene& parent);

		void spawn_new_player();
		// Handles keyboard events to move the player around.
		void interact_player(mage::ui::UI& ui);

		void on(const evt::killed_event &e) override;

		void teleball_hit(const math::vec2& new_pos);

		mage::entity::entity * get_player() {
			return player_entity;
		}

		void set_teleball_controller(struct teleball_controller *tdat) {
			if (this->tdat) throw std::runtime_error("already set tb ctrller");
			this->tdat = tdat;
		}

		void fail_level(level_failed_event::reason rsn) {
			events.fire(level_failed_event{rsn});
		}

		void complete_level() {
			events.fire(level_completed_event{});
		}

		mage::event::subscribable<level_completed_event> level_completed() {
			return events;
		}

		mage::event::subscribable<level_failed_event> level_failed() {
			return events;
		}
	private:
		//void kill_the_player(player_died_event::reason rsn=player_died_event::ReasonHazard);

		entity * player_entity{};
		mage::phys::simulated_motion * player_motion{};
		std::shared_ptr<const mage::prefab::entity_factory> player_prefab;
		mage::event::source<level_completed_event, level_failed_event> events;

		const level_data& ldat;
		struct teleball_controller * tdat{};
	};

	struct teleball_controller : game_system,
		mage::event::handler<level_restarted_event>
	{
		teleball_controller(player_data& pdat, level_data& ldat, scene& parent);

		void spawn_ball(math::vec2 clicked_world_pos);
		void on(const level_restarted_event &e) override;

		bool last_spawn_failed() const {
			return m_last_spawn_failed;
		}

		int balls_left() const {
			return ldat.ldata().max_moves - balls_used;
		}

		bool out_of_balls() const {
			return balls_used >= ldat.ldata().max_moves;
		}

		bool under_par() const {
			return balls_used <= ldat.ldata().par_moves;
		}

		int moves_taken() const {
			return balls_used;
		}
	private:
		player_data& pdat;
		level_data& ldat;

		int balls_used = 0;
		bool m_last_spawn_failed = false;
		double allowed_to_spawn_at = 0;

		const static inline auto teleball_path = "pfb/orbbase.prefab";
	};

	struct play_scene : scene,
		mage::event::handler<level_completed_event>,
		mage::event::handler<level_failed_event> {
		play_scene(const std::string& level_path);

		bool did_win() const {return level_won;};

		void on(const level_completed_event &e) override;
		void on(const level_failed_event &e) override;
	protected:
		void loop() override;
		bool wants_to_exit() override {return level_won || level_exited;}
	private:
		void load_level();
		void try_dbg_reload_level();

		level_data * ldat{};
		player_data * pdat{};
		teleball_controller * tdat{};

		std::string level_path;

		enum state_t {
			StatePlaying, // Game is playing
			StatePaused,  // Game is paused

			StateFailed,  // Player failed
			StateFinished, // Level finished

			// debug states

			StateLevelFailedToLoad // Game is showing an error message
		} state = StatePlaying;

		bool level_won = false;
		bool level_exited = false;
		const char * fail_message = "";

		std::string last_error_message;
	};
};
