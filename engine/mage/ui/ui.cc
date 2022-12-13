#include "ui.h"
#include "mage/draw/impl.h"

namespace mage::ui {
	split_record::split_record(pane_record& parent, int dim, int spl, bool end) :
		pane_record(parent), pos(end ? dim - spl : spl) {
	}

	std::unique_ptr<draw::canvas> hsplit_record::do_update_split() {
		if (!second_split) {
			return parent_canvas.subcanvas(0, 0, pos, parent_canvas.height);
		}
		else {
			return parent_canvas.subcanvas(pos + 1, 0, parent_canvas.width - (pos + 1), parent_canvas.height);
		}
	}

	std::unique_ptr<draw::canvas> vsplit_record::do_update_split() {
		if (!second_split) {
			return parent_canvas.subcanvas(0, 0, parent_canvas.width, pos);
		}
		else {
			return parent_canvas.subcanvas(0, pos + 1, parent_canvas.width, parent_canvas.height - (pos + 1));
		}
	}

	void UI::fill_with_scene(const draw::camera &cam, entity::scene &sc) {
        last_known_scene_pos = top().get_screen_offset();
		last_known_scene_transform = draw::draw_scene(top().current_canvas(), cam, sc);
	}
	void UI::fill_with_scene_framed(const draw::camera &cam, entity::scene &sc) {
        last_known_scene_pos = top().get_screen_offset();
		last_known_scene_transform = draw::draw_scene(top().current_canvas(), cam, sc, true);
	}

	void UI::print_text(const std::string_view text) {
		math::ivec2 end_pos = cursor().pos + math::ivec2(text.size(), 0);
        int i = 0;
		for (math::ivec2 p = cursor().pos; i < text.size(); ++p.x, ++i) {
            if (top().current_canvas().contains(p)) top().current_canvas().at(p) = {.c = text[i], .r = text_r, .g = text_g, .b = text_b};
		}
        cursor().pos = end_pos;
    }

    void UI::next_line() {
        cursor().last_line_pos = cursor().pos;
        cursor().pos = math::ivec2(0, cursor().pos.y + 1);
	}

    void UI::same_line() {
        cursor().pos = cursor().last_line_pos;
    }
}
