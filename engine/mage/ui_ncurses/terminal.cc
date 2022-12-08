#include <ncurses.h>
#include "terminal.h"

namespace mage::ui {
    key_event create_pressed_event(int ckey) {
        switch (ckey) {
            case KEY_ENTER: return {K_RETURN, input_state::Pressed};

			case ' ': return {K_SPACE, input_state::Pressed};
		    case '"': return {K_QUOTEDBL, input_state::Pressed};
		    case '#': return {K_HASH, input_state::Pressed};
		    case '%': return {K_PERCENT, input_state::Pressed};
		    case '$': return {K_DOLLAR, input_state::Pressed};
		    case '&': return {K_AMPERSAND, input_state::Pressed};
		    case '\'': return {K_QUOTE, input_state::Pressed};
		    case '(': return {K_LEFTPAREN, input_state::Pressed};
		    case ')': return {K_RIGHTPAREN, input_state::Pressed};
		    case '*': return {K_ASTERISK, input_state::Pressed};
		    case '+': return {K_PLUS, input_state::Pressed};
		    case ',': return {K_COMMA, input_state::Pressed};
		    case '-': return {K_MINUS, input_state::Pressed};
		    case '.': return {K_PERIOD, input_state::Pressed};
		    case '/': return {K_SLASH, input_state::Pressed};
		    case '0': return {K_0, input_state::Pressed};
		    case '1': return {K_1, input_state::Pressed};
		    case '2': return {K_2, input_state::Pressed};
		    case '3': return {K_3, input_state::Pressed};
		    case '4': return {K_4, input_state::Pressed};
		    case '5': return {K_5, input_state::Pressed};
		    case '6': return {K_6, input_state::Pressed};
		    case '7': return {K_7, input_state::Pressed};
		    case '8': return {K_8, input_state::Pressed};
		    case '9': return {K_9, input_state::Pressed};
		    case ':': return {K_COLON, input_state::Pressed};
		    case ';': return {K_SEMICOLON, input_state::Pressed};
		    case '<': return {K_LESS, input_state::Pressed};
		    case '=': return {K_EQUALS, input_state::Pressed};
		    case '>': return {K_GREATER, input_state::Pressed};
		    case '?': return {K_QUESTION, input_state::Pressed};
		    case '@': return {K_AT, input_state::Pressed};
		    case '[': return {K_LEFTBRACKET, input_state::Pressed};
		    case '\\': return {K_BACKSLASH, input_state::Pressed};
		    case ']': return {K_RIGHTBRACKET, input_state::Pressed};
		    case '^': return {K_CARET, input_state::Pressed};
		    case '_': return {K_UNDERSCORE, input_state::Pressed};
		    case '`': return {K_BACKQUOTE, input_state::Pressed};

            case 'a': return {K_a, input_state::Pressed};
            case 'A': return {K_a, input_state::Pressed, KM_CAPITAL};
            case 'b': return {K_b, input_state::Pressed};
            case 'B': return {K_b, input_state::Pressed, KM_CAPITAL};
            case 'c': return {K_c, input_state::Pressed};
            case 'C': return {K_c, input_state::Pressed, KM_CAPITAL};
            case 'd': return {K_d, input_state::Pressed};
            case 'D': return {K_d, input_state::Pressed, KM_CAPITAL};
            case 'e': return {K_e, input_state::Pressed};
            case 'E': return {K_e, input_state::Pressed, KM_CAPITAL};
            case 'f': return {K_f, input_state::Pressed};
            case 'F': return {K_f, input_state::Pressed, KM_CAPITAL};
            case 'g': return {K_g, input_state::Pressed};
            case 'G': return {K_g, input_state::Pressed, KM_CAPITAL};
            case 'h': return {K_h, input_state::Pressed};
            case 'H': return {K_h, input_state::Pressed, KM_CAPITAL};
            case 'i': return {K_i, input_state::Pressed};
            case 'I': return {K_i, input_state::Pressed, KM_CAPITAL};
            case 'j': return {K_j, input_state::Pressed};
            case 'J': return {K_j, input_state::Pressed, KM_CAPITAL};
            case 'k': return {K_k, input_state::Pressed};
            case 'K': return {K_k, input_state::Pressed, KM_CAPITAL};
            case 'l': return {K_l, input_state::Pressed};
            case 'L': return {K_l, input_state::Pressed, KM_CAPITAL};
            case 'm': return {K_m, input_state::Pressed};
            case 'M': return {K_m, input_state::Pressed, KM_CAPITAL};
            case 'n': return {K_n, input_state::Pressed};
            case 'N': return {K_n, input_state::Pressed, KM_CAPITAL};
            case 'o': return {K_o, input_state::Pressed};
            case 'O': return {K_o, input_state::Pressed, KM_CAPITAL};
            case 'p': return {K_p, input_state::Pressed};
            case 'P': return {K_p, input_state::Pressed, KM_CAPITAL};
            case 'q': return {K_q, input_state::Pressed};
            case 'Q': return {K_q, input_state::Pressed, KM_CAPITAL};
            case 'r': return {K_r, input_state::Pressed};
            case 'R': return {K_r, input_state::Pressed, KM_CAPITAL};
            case 's': return {K_s, input_state::Pressed};
            case 'S': return {K_s, input_state::Pressed, KM_CAPITAL};
            case 't': return {K_t, input_state::Pressed};
            case 'T': return {K_t, input_state::Pressed, KM_CAPITAL};
            case 'u': return {K_u, input_state::Pressed};
            case 'U': return {K_u, input_state::Pressed, KM_CAPITAL};
            case 'v': return {K_v, input_state::Pressed};
            case 'V': return {K_v, input_state::Pressed, KM_CAPITAL};
            case 'w': return {K_w, input_state::Pressed};
            case 'W': return {K_w, input_state::Pressed, KM_CAPITAL};
            case 'x': return {K_x, input_state::Pressed};
            case 'X': return {K_x, input_state::Pressed, KM_CAPITAL};
            case 'y': return {K_y, input_state::Pressed};
            case 'Y': return {K_y, input_state::Pressed, KM_CAPITAL};
            case 'z': return {K_z, input_state::Pressed};
            case 'Z': return {K_z, input_state::Pressed, KM_CAPITAL};

		    case KEY_F(1): return {K_F1, input_state::Pressed};
		    case KEY_F(2): return {K_F2, input_state::Pressed};
		    case KEY_F(3): return {K_F3, input_state::Pressed};
		    case KEY_F(4): return {K_F4, input_state::Pressed};
		    case KEY_F(5): return {K_F5, input_state::Pressed};
		    case KEY_F(6): return {K_F6, input_state::Pressed};
		    case KEY_F(7): return {K_F7, input_state::Pressed};
		    case KEY_F(8): return {K_F8, input_state::Pressed};
		    case KEY_F(9): return {K_F9, input_state::Pressed};
		    case KEY_F(10): return {K_F10, input_state::Pressed};
		    case KEY_F(11): return {K_F11, input_state::Pressed};
		    case KEY_F(12): return {K_F12, input_state::Pressed};

            case KEY_PRINT: return {K_PRINTSCREEN, input_state::Pressed};
            case KEY_HOME:  return {K_HOME, input_state::Pressed};
            case KEY_PPAGE: return {K_PAGEUP, input_state::Pressed};
            case KEY_END:   return {K_END, input_state::Pressed};
            case KEY_NPAGE: return {K_PAGEDOWN, input_state::Pressed};
            case KEY_RIGHT: return {K_RIGHT, input_state::Pressed};
            case KEY_SRIGHT: return {K_RIGHT, input_state::Pressed, KM_SHIFT};
            case KEY_LEFT: return {K_LEFT, input_state::Pressed};
            case KEY_SLEFT: return {K_LEFT, input_state::Pressed, KM_SHIFT};
            case KEY_DOWN: return {K_DOWN, input_state::Pressed};
            case KEY_UP: return {K_UP, input_state::Pressed};

            case ('a') & 0x1f: return {K_a, input_state::Pressed, KM_CTRL};
            case ('b') & 0x1f: return {K_b, input_state::Pressed, KM_CTRL};
            case ('c') & 0x1f: return {K_c, input_state::Pressed, KM_CTRL};
            case ('d') & 0x1f: return {K_d, input_state::Pressed, KM_CTRL};
            case ('e') & 0x1f: return {K_e, input_state::Pressed, KM_CTRL};
            case ('f') & 0x1f: return {K_f, input_state::Pressed, KM_CTRL};
            case ('g') & 0x1f: return {K_g, input_state::Pressed, KM_CTRL};
            case ('h') & 0x1f: return {K_h, input_state::Pressed, KM_CTRL};
            case ('i') & 0x1f: return {K_i, input_state::Pressed, KM_CTRL};
            case ('j') & 0x1f: return {K_j, input_state::Pressed, KM_CTRL};
            case ('k') & 0x1f: return {K_k, input_state::Pressed, KM_CTRL};
            case ('l') & 0x1f: return {K_l, input_state::Pressed, KM_CTRL};
            case ('m') & 0x1f: return {K_m, input_state::Pressed, KM_CTRL};
            case ('n') & 0x1f: return {K_n, input_state::Pressed, KM_CTRL};
            case ('o') & 0x1f: return {K_o, input_state::Pressed, KM_CTRL};
            case ('p') & 0x1f: return {K_p, input_state::Pressed, KM_CTRL};
            case ('q') & 0x1f: return {K_q, input_state::Pressed, KM_CTRL};
            case ('r') & 0x1f: return {K_r, input_state::Pressed, KM_CTRL};
            case ('s') & 0x1f: return {K_s, input_state::Pressed, KM_CTRL};
            case ('t') & 0x1f: return {K_t, input_state::Pressed, KM_CTRL};
            case ('u') & 0x1f: return {K_u, input_state::Pressed, KM_CTRL};
            case ('v') & 0x1f: return {K_v, input_state::Pressed, KM_CTRL};
            case ('w') & 0x1f: return {K_w, input_state::Pressed, KM_CTRL};
            case ('x') & 0x1f: return {K_x, input_state::Pressed, KM_CTRL};
            case ('y') & 0x1f: return {K_y, input_state::Pressed, KM_CTRL};
            case ('z') & 0x1f: return {K_z, input_state::Pressed, KM_CTRL};

            default: return {K_NONE};
        }
    }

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
        int kc;
        keystates.clear();
        while ((kc = getch()) != ERR) {
            if (kc == KEY_RESIZE) continue;
            if (kc == KEY_MOUSE) {
            }
            else {
                auto evt = create_pressed_event(kc);
                if (evt.key != K_NONE) keystates[evt.key] = evt;
            }
        }

        napms(50);
    }

    key_event terminal::key_state(k_key k) {
        return keystates.contains(k) ? keystates.at(k) : key_event{k};
    }

    std::vector<key_event> terminal::key_events() {
        std::vector<key_event> r{};
        for (const auto& [_, v] : keystates) r.push_back(v);
        return r;
    }

    terminal::terminal() {
        initscr();
        noecho();
        curs_set(0);
        clear();
        timeout(0);
    }

    terminal::~terminal() {
        echo();
        endwin();
    }
};
