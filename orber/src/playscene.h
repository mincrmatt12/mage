#include "mage/entity/system.h"
#include <mage/entity/scene.h>
#include <mage/prefab/prefab.h>
#include <mage/draw/camera.h>
#include <mage/ui/ui.h>
#include <mage/phys/motion.h>

namespace orber {
	using namespace mage::entity;
	namespace math = mage::math;

	struct level_data : game_system {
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
	};

	struct player_data : game_system,
		mage::event::handler<evt::killed_event>  // For keeping track of when the player dies
	{
		player_data(const std::string& player_prefab_path, const level_data& level_dat, scene& parent);

		void spawn_new_player();
		void draw_player_view(mage::ui::UI& ui);
		// Handles keyboard events to move the player around.
		void interact_player();

		void on(const evt::killed_event &e) override {};

	private:
		entity * player_entity{};
		mage::draw::local_camera * player_camera{};
		mage::phys::simulated_motion * player_motion{};
		std::shared_ptr<const mage::prefab::entity_factory> player_prefab;
		const level_data& ldat;
	};

	struct play_scene : scene {
		play_scene(const std::string& level_path);

		void loop() override;

		bool did_win() const {return false;};
	private:
		level_data * ldat;
		player_data * pdat;
	};
};
