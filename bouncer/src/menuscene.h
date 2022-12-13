#pragma once

#include "playscene.h"

namespace bouncer {
	struct level_seq {
		level_seq() {reload();}
		level_seq(const std::string& lsp) : level_seq_path(lsp) {reload();}

		void reload();

		std::vector<std::pair<std::string, level_data::ldat>> sequence;
	private:
		std::string level_seq_path = "dat/levelseq";
	};

	struct menu_scene : mage::entity::scene {
		menu_scene() {}
		menu_scene(const std::string &lsp) : lsq(lsp) {}

	protected:
		void loop() override;
		void on_child_exited() override;
	private:
		void draw_title(mage::ui::UI&);
		void draw_selector(mage::ui::UI&);

		bool can_back() const;
		bool can_for()  const;

		int actual_selected_idx() const;

		void complete_level(const std::string& name);
		void rescan_complete();

		void start_level();

		// Which levels has the player completed
		std::set<std::string> completed_levels{};

		level_seq lsq;
		int selected_level_idx = 0;
		int next_to_play = 0;

		std::string active_level_id{};
		std::shared_ptr<play_scene> active_level{};
	};
}
