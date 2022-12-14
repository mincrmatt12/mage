#include "menuscene.h"
#include "mage/ui/environment.h"

#include <mage/asset/mgr.h>

namespace bouncer {
    void level_seq::reload() {
        sequence.clear();
        auto blb = mage::asset::asset_manager::default_instance().read(level_seq_path);
        auto cont = mage::asset::load_from_blob(blb);
        if (!cont.holds_subnode_of<mage::data::collection_node>()) throw std::runtime_error("level seq not list of level names");
        for (const auto& x : cont.as_subnode<mage::data::collection_node>().data) {
            auto fpath = std::get<std::string>(x);
            auto ldat  = mage::asset::asset_manager::default_instance().load<level_data::ldat>(fpath + "/level.info");
            sequence.push_back({fpath, *ldat});
        }
    }

    using namespace mage::ui;

    void menu_scene::rescan_complete() {
        for (next_to_play = 0; next_to_play < lsq.sequence.size(); ++next_to_play) {
            if (!completed_levels.contains(lsq.sequence.at(next_to_play).first)) break;
        }
    }

    void menu_scene::complete_level(const std::string &name) {
        if (completed_levels.contains(name)) return;
        completed_levels.insert(name);
        rescan_complete();
    }

    void menu_scene::loop() {
        UI ui{global_environment_cfg.screen->begin_frame()};

        draw_title(ui);
        draw_selector(ui);

        // DEBUG: if user presses 9, allow them to access all levels
        if (global_environment_cfg.input->key_state(K_9).is == input_state::Pressed) {
            for (const auto &[l, _] : lsq.sequence) complete_level(l);
        }
        if (global_environment_cfg.input->key_state(K_8).is == input_state::Pressed) {
            mage::asset::asset_manager::default_instance().reset_cache();
            lsq.reload();
            rescan_complete();
        }

        if (can_back() && global_environment_cfg.input->key_state(mage::ui::K_LEFT).is == input_state::Pressed) {
            --selected_level_idx;
        }
        if (can_for() && global_environment_cfg.input->key_state(mage::ui::K_RIGHT).is == input_state::Pressed) {
            ++selected_level_idx;
        }

        else if (global_environment_cfg.input->key_state(mage::ui::K_RETURN).is == input_state::Pressed) {
            start_level();
        }

        global_environment_cfg.screen->end_frame();
    }

    bool menu_scene::can_back() const {
        return selected_level_idx != 0;
    }

    bool menu_scene::can_for() const {
        if (completed_levels.size() == lsq.sequence.size()) return selected_level_idx + 1 < lsq.sequence.size();
        return selected_level_idx < completed_levels.size();
    }

    int menu_scene::actual_selected_idx() const {
        if (completed_levels.size() == lsq.sequence.size()) return selected_level_idx;
        else {
            if (selected_level_idx == 0) return next_to_play;
            int j = selected_level_idx - 1;
            int i = 0;
            while (j--) {
                while (i < completed_levels.size() && !completed_levels.contains(lsq.sequence[i].first)) ++i;
                ++i;
            }
            return i;
        }
    }

    void menu_scene::draw_selector(mage::ui::UI& ui) {
        ui.cursor_pos().y = ui.get_pane_size().y - 11;
        ui.hcenter();
        ui.add_center_text("press enter to play");
        ui.hcenter();
        if (can_back() || can_for()) ui.add_center_text("use arrow keys to select");
        ui.next_line();
        ui.hcenter();
        const auto& nm = lsq.sequence.at(actual_selected_idx());
        ui.add_center_text(can_back() ? "< " : "  ", nm.second.level_name, can_for() ? " >" : "  ");
        if (completed_levels.contains(nm.first)) {
            ui.hcenter();
            ui.set_text_fg(0x70, 0xff, 0x70);
            ui.add_center_text("COMPLETED");
            ui.set_text_fg(0xff, 0xff, 0xff);
        }

        if (completed_levels.size() == lsq.sequence.size()) {
            ui.vcenter();
            ui.hcenter();
            ui.set_text_fg(0xff, 0x90, 0x70);
            ui.add_center_text("CONGRATURATION");
            ui.hcenter();
            ui.set_text_fg(0xff, 0xff, 0xff);
            ui.add_center_text("you have completed all levels");
        }
    }

    void menu_scene::draw_title(mage::ui::UI& ui) {
        ui.next_line();
        ui.next_line();
        ui.hcenter();
        ui.add_center_text("bouncer");
    }

    void menu_scene::start_level() {
        active_level_id = lsq.sequence.at(actual_selected_idx()).first;
        active_level = std::make_shared<play_scene>(active_level_id);
        start_child_scene(active_level);
    }

    void menu_scene::on_child_exited() {
        if (active_level->did_win()) completed_levels.insert(active_level_id);
        selected_level_idx = 0;
        rescan_complete();
        active_level.reset();
    }
}
