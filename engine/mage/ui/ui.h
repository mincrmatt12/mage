#pragma once

#include "mage/draw/camera.h"
#include "mage/draw/canvas.h"
#include "mage/draw/shapes.h"
#include "mage/entity/scene.h"
#include <stack>

namespace mage::ui {
	struct cursor {
		math::ivec2 pos;
		math::ivec2 last_line_pos;
		struct pane_record& parent;

		void reset() {
			pos = last_line_pos = {};
		}
	};

	struct pane_record {
		virtual ~pane_record() {};
		virtual draw::canvas& current_canvas() = 0;

		math::ivec2 get_screen_offset() {
			return parent_offset + get_local_offset();
		}

		cursor curs{{}, {}, *this};

	protected:
		pane_record(pane_record& parent) : parent_canvas(parent.current_canvas()), parent_offset(parent.get_screen_offset()) {};
		pane_record(draw::canvas& parent) : parent_canvas(parent) {};

		virtual math::ivec2 get_local_offset() {
			return {};
		}

		draw::canvas& parent_canvas;
		const math::ivec2 parent_offset{};
	};

	struct root_record : pane_record {
		root_record(draw::canvas& root) : pane_record(root) {};

		draw::canvas & current_canvas() override {
			return parent_canvas;
		}
	};

	struct split_record : pane_record {
		split_record(pane_record& parent, int dimension, int split, bool from_end);
		void next_split() {
			second_split = true;
			curs.reset();
			split_buffer = do_update_split();
		}

		draw::canvas & current_canvas() override {
			if (!split_buffer) split_buffer = do_update_split();
			return *split_buffer;
		}
	protected:
		virtual std::unique_ptr<draw::canvas> do_update_split() = 0;

		std::unique_ptr<draw::canvas> split_buffer;
		bool second_split = false;
		const int pos{};
	};

	struct hsplit_record : split_record {
		hsplit_record(pane_record& parent, int pos, bool from_right) :
			split_record(parent, parent.current_canvas().width, pos, from_right) {
			parent_canvas.subcanvas(this->pos, 0, 1, parent_canvas.height)->fill({.c='|'});
		}

	protected:
		math::ivec2 get_local_offset() override {
			return second_split ? math::ivec2{pos + 1, 0} : math::ivec2{};
		}

		std::unique_ptr<draw::canvas> do_update_split() override;
	};

	struct vsplit_record : split_record {
		vsplit_record(pane_record& parent, int pos, bool from_bottom) :
			split_record(parent, parent.current_canvas().height, pos, from_bottom) {
			parent_canvas.subcanvas(0, this->pos, parent_canvas.width, 1)->fill({.c='-'});
		}

	protected:
		math::ivec2 get_local_offset() override {
			return second_split ? math::ivec2{0, pos + 1} : math::ivec2{};
		}

		std::unique_ptr<draw::canvas> do_update_split() override;
	};

	struct floating_record : pane_record {
		floating_record(pane_record& parent, int x, int y, int w, int h, bool fill=true) :
			pane_record(parent) {
			if (fill) parent.current_canvas().subcanvas(x, y, w, h)->fill(draw::character{' '});
			draw::draw_frame(parent.current_canvas(), x, y, w, h);
			buf = parent.current_canvas().subcanvas(x + 1, y + 1, w - 2, h - 2);
		}

		draw::canvas & current_canvas() override {
			return *buf;
		}
	protected:
		math::ivec2 get_local_offset() override {
			return 1;
		}
	private:
		std::unique_ptr<draw::canvas> buf;
	};

	class UI {
		// Stack of UI panels.
		std::stack<std::unique_ptr<pane_record>> panes{};
		math::mat3 last_known_scene_transform{};
		math::vec2 last_known_scene_pos{};

		pane_record& top() {
			return *panes.top();
		}

		cursor& cursor() {
			return top().curs;
		}

		template<typename T, typename ...Args>
		void push(Args&& ...args) {
			panes.push(std::make_unique<T>(std::forward<Args>(args)...));
		}
		
		void pop() {
			panes.pop();
		}

	public:
		UI(draw::canvas& root) {
			push<root_record>(root);
		}
		UI(const UI&) = delete;
		UI(UI&&) = default;
		UI& operator=(const UI&) = delete;
		UI& operator=(UI&&) = default;

		// Check if the current pane size is at least the given size, if not draw an error message and return false.
		bool require_size(int width, int height) {
			if (get_pane_size().x < width || get_pane_size().y < height) {
				add_text("window too small");
				add_text("please make it larger");
				return false;
			}
			return true;
		}
		
		// Split the screen into two sections, one above the other. If from_bottom is true, the height is used relative to the bottom of the screen.
		void open_vsplit(int height, bool from_bottom=true) {
			push<vsplit_record>(top(), height, from_bottom);
		}

		// Split the screen into two sections, one left of the other. If from_bottom is true, the height is used relative to the right of the screen.
		void open_hsplit(int width, bool from_right=true) {
			push<hsplit_record>(top(), width, from_right);
		}

		// Switch which pane of the current v/hsplit is active.
		void next_split() {
			dynamic_cast<split_record &>(top()).next_split();
		}

		// Open a floating window inside the current split.
		void open_window(int x, int y, int w, int h) {
			push<floating_record>(top(), x, y, w, h);
		}

		// Open a floating window inside the current split with filling in its contents (only drawing the frame)
		void open_frame(int x, int y, int w, int h) {
			push<floating_record>(top(), x, y, w, h, false);
		}

		// Open a window centered with the given w/h
		void open_centred(int w, int h) {
			auto wh = math::ivec2(w, h);
			auto tl = get_pane_size() / 2 - wh / 2;
			open_window(tl.x, tl.y, w, h);
		}

		// Close the last opened pane (split/window)
		void close() {
			pop();
		}

		// Colour to print text with.
		uint8_t text_r{0xff}, text_g{0xff}, text_b{0xff};
		// Set colour in one call
		void set_text_fg(uint8_t r, uint8_t g, uint8_t b) {
			text_r = r;
			text_g = g;
			text_b = b;
		}

		// Fill the current pane with a scene drawn from a camera.
		void fill_with_scene(const draw::camera& cam, entity::scene& sc);
		// Fill the current pane with a scene drawn from a camera with a frame.
		//
		// See also draw::draw_scene
		void fill_with_scene_framed(const draw::camera& cam, entity::scene& sc);

		// Print without newline
		void print_text(const std::string_view text);
		template<typename T>
			requires requires(const T& t) {
				{std::to_string(t)} -> std::convertible_to<std::string>;
			}
		void print_text(const T& t) {
			print_text(std::to_string(t));
		}

		// Length of formatted text.
		template<typename T>
			requires requires(const T& t) {
				{std::to_string(t)} -> std::convertible_to<std::string>;
			}
		size_t formatted_size(const T& t) {
			return std::to_string(t).size();
		}
		size_t formatted_size(const std::string_view text) {
			return text.size();
		}

		// Given a coordinate in the 
		math::vec2 viewport_to_world(math::vec2 viewport) {
			return last_known_scene_transform * (viewport - last_known_scene_pos);
		}

		void next_line();
		void same_line();

		// Write a line of text
		template<typename ...Args>
		void add_text(const Args& ...args) {
			(print_text(args), ...);
			next_line();
		}

		template<typename ...Args>
		void add_center_text(const Args& ...args) {
			cursor().pos.x -= (formatted_size(args) + ...) / 2;
			add_text(args...);
		}

		template<typename ...Args>
		void add_right_text(const Args& ...args) {
			cursor().pos.x -= (formatted_size(args) + ...);
			add_text(args...);
		}

		void hcenter() {
			cursor().pos.x = get_pane_size().x / 2;
		}
		void vcenter() {
			cursor().pos.y = get_pane_size().y / 2;
		}

		void hright() {
			cursor().pos.x = get_pane_size().x;
		}

		void hleft() {
			cursor().pos.x = 0;
		}

		math::ivec2& cursor_pos() {
			return cursor().pos;
		}

		void tab(int x) {
			same_line();
			cursor_pos().x = std::max(x, cursor_pos().x);
		}

		math::ivec2 get_pane_size() {
			return {(int)top().current_canvas().width, (int)top().current_canvas().height};
		}

		draw::canvas& underlying() {
			return top().current_canvas();
		}

		void highlight_outline(uint8_t r, uint8_t g, uint8_t b) {
			draw::draw_outline(underlying(), 0, 0, get_pane_size().x, get_pane_size().y, {.c = ' ', .br=r, .bg=g, .bb=b});
		}
	};
}
