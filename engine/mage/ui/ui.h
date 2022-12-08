#pragma once

#include "mage/draw/camera.h"
#include "mage/draw/canvas.h"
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

		cursor curs{{}, {}, *this};
	protected:
		pane_record(pane_record& parent) : parent_canvas(parent.current_canvas()) {};
		pane_record(draw::canvas& parent) : parent_canvas(parent) {};

		draw::canvas& parent_canvas;
	};

	struct root_record : pane_record {
		root_record(draw::canvas& root) : pane_record(root) {};

		draw::canvas & current_canvas() override {
			return parent_canvas;
		}
	};

	struct split_record : pane_record {
		split_record(pane_record& parent, size_t dimension, size_t split, bool from_end);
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
		const size_t pos{};
	};

	struct hsplit_record : split_record {
		hsplit_record(pane_record& parent, size_t pos, bool from_right) :
			split_record(parent, parent.current_canvas().width, pos, from_right) {
			parent_canvas.subcanvas(this->pos, 0, 1, parent_canvas.height)->fill({.c='|'});
		}

	protected:
		std::unique_ptr<draw::canvas> do_update_split() override;
	};

	struct vsplit_record : split_record {
		vsplit_record(pane_record& parent, size_t pos, bool from_bottom) :
			split_record(parent, parent.current_canvas().height, pos, from_bottom) {
			parent_canvas.subcanvas(0, this->pos, parent_canvas.width, 1)->fill({.c='-'});
		}

	protected:
		std::unique_ptr<draw::canvas> do_update_split() override;
	};

	class UI {
		// Stack of UI panels.
		std::stack<std::unique_ptr<pane_record>> panes{};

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
		
		void open_vsplit(size_t height, bool from_bottom=true) {
			push<vsplit_record>(top(), height, from_bottom);
		}

		void open_hsplit(size_t width, bool from_right=true) {
			push<hsplit_record>(top(), width, from_right);
		}

		void next_split() {
			dynamic_cast<split_record &>(top()).next_split();
		}

		void close() {
			pop();
		}

		uint8_t text_r{0xff}, text_g{0xff}, text_b{0xff};
		// Set colour in one call
		void set_text_fg(uint8_t r, uint8_t g, uint8_t b) {
			text_r = r;
			text_g = g;
			text_b = b;
		}

		void fill_with_scene(const draw::camera& cam, entity::scene& sc);

		// Print without newline
		void print_text(const std::string_view text);
		template<typename T>
			requires requires(const T& t) {
				{std::to_string(t)} -> std::convertible_to<std::string>;
			}
		void print_text(const T& t) {
			print_text(std::to_string(t));
		}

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

		void next_line();
		void same_line();

		// Write a line of text
		template<typename ...Args>
		void add_text(const Args& ...args) {
			(print_text(args), ...);
			next_line();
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
	};
}
