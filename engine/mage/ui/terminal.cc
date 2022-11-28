#include <ncurses.h>
#include "terminal.h"

namespace mage::ui {
    draw::canvas& terminal::begin_frame() {
        int maxy, maxx; getmaxyx(stdscr, maxy, maxx);
        active_canvas = std::make_unique<terminal_canvas>(maxx, maxy);
        return *active_canvas;
    }

    void terminal::end_frame() {
        active_canvas->sync_with_curses();
        active_canvas.reset();
        refresh();
    }

    void terminal_canvas::sync_with_curses() {
        for (size_t row = 0; row < height; ++row) {
            for (size_t col = 0; col < width; ++col) {
                mvaddch(row, col, this->at(col, row).c);
            }
        }
    }

    void terminal::loop() {
        napms(20);
    }

    terminal::terminal() {
        initscr();
        noecho();
        curs_set(0);
        clear();
    }

    terminal::~terminal() {
        echo();
        endwin();
    }
};
