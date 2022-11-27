#include <ncurses.h>
#include "terminal.h"

namespace mage::ui {
    draw::canvas& terminal::begin_frame() {
        int maxy, maxx; getmaxyx(stdscr, maxy, maxx);
        active_canvas = std::make_unique<terminal_canvas>(maxx, maxy);
        return *active_canvas;
    }

    void terminal_canvas::sync_with_curses() {
        for (size_t row = 0; row < height; ++row) {
            for (size_t col = 0; col < width; ++col) {
                mvaddch(row, col, this->at(col, row).c);
            }
        }
    }
};
