#include "kcode.h"

namespace mage::ui {
	char to_character(k_modifier mod, k_key ky) {
		char cl{}, ch{};

		switch (ky) {
			case K_RETURN: return '\n';
			case K_TAB: return '\t';

			case K_SPACE: return ' ';
		    case K_QUOTEDBL: return '"';
		    case K_HASH: return '#';
		    case K_PERCENT: return '%';
		    case K_DOLLAR: return '$';
		    case K_AMPERSAND: return '&';
		    case K_QUOTE: return '\'';
		    case K_LEFTPAREN: return '(';
		    case K_RIGHTPAREN: return ')';
		    case K_ASTERISK: return '*';
		    case K_PLUS: return '+';
		    case K_COMMA: return ',';
		    case K_MINUS: return '-';
		    case K_PERIOD: return '.';
		    case K_SLASH: return '/';
		    case K_0: return '0';
		    case K_1: return '1';
		    case K_2: return '2';
		    case K_3: return '3';
		    case K_4: return '4';
		    case K_5: return '5';
		    case K_6: return '6';
		    case K_7: return '7';
		    case K_8: return '8';
		    case K_9: return '9';
		    case K_COLON: return ':';
		    case K_SEMICOLON: return ';';
		    case K_LESS: return '<';
		    case K_EQUALS: return '=';
		    case K_GREATER: return '>';
		    case K_QUESTION: return '?';
		    case K_AT: return '@';
		    case K_LEFTBRACKET: return '[';
		    case K_BACKSLASH: return '\\';
		    case K_RIGHTBRACKET: return ']';
		    case K_CARET: return '^';
		    case K_UNDERSCORE: return '_';
		    case K_BACKQUOTE: return '`';

            case K_a: cl = 'a'; ch = 'A'; break;
            case K_b: cl = 'b'; ch = 'B'; break;
            case K_c: cl = 'c'; ch = 'C'; break;
            case K_d: cl = 'd'; ch = 'D'; break;
            case K_e: cl = 'e'; ch = 'E'; break;
            case K_f: cl = 'f'; ch = 'F'; break;
            case K_g: cl = 'g'; ch = 'G'; break;
            case K_h: cl = 'h'; ch = 'H'; break;
            case K_i: cl = 'i'; ch = 'I'; break;
            case K_j: cl = 'j'; ch = 'J'; break;
            case K_k: cl = 'k'; ch = 'K'; break;
            case K_l: cl = 'l'; ch = 'L'; break;
            case K_m: cl = 'm'; ch = 'M'; break;
            case K_n: cl = 'n'; ch = 'N'; break;
            case K_o: cl = 'o'; ch = 'O'; break;
            case K_p: cl = 'p'; ch = 'P'; break;
            case K_q: cl = 'q'; ch = 'Q'; break;
            case K_r: cl = 'r'; ch = 'R'; break;
            case K_s: cl = 's'; ch = 'S'; break;
            case K_t: cl = 't'; ch = 'T'; break;
            case K_u: cl = 'u'; ch = 'U'; break;
            case K_v: cl = 'v'; ch = 'V'; break;
            case K_w: cl = 'w'; ch = 'W'; break;
            case K_x: cl = 'x'; ch = 'X'; break;
            case K_y: cl = 'y'; ch = 'Y'; break;
            case K_z: cl = 'z'; ch = 'Z'; break;

			default: return 0;
		}

		if (mod & (KM_CAPITAL | KM_SHIFT)) return ch;
		return cl;
	}
}
