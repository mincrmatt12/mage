#include "win.h"
#include "SDL_surface.h"

#include <SDL.h>
#include <iostream>

namespace mage::ui {
    k_key sdl_to_mage(SDL_Keycode kc) {
        switch (kc) {
            default: return K_NONE;

		    case SDLK_RETURN: return K_RETURN;
		    case SDLK_ESCAPE: return K_ESCAPE;
		    case SDLK_BACKSPACE: return K_BACKSPACE;
		    case SDLK_TAB: return K_TAB;
		    case SDLK_SPACE: return K_SPACE;
		    case SDLK_EXCLAIM: return K_EXCLAIM;
		    case SDLK_QUOTEDBL: return K_QUOTEDBL;
		    case SDLK_HASH: return K_HASH;
		    case SDLK_PERCENT: return K_PERCENT;
		    case SDLK_DOLLAR: return K_DOLLAR;
		    case SDLK_AMPERSAND: return K_AMPERSAND;
		    case SDLK_QUOTE: return K_QUOTE;
		    case SDLK_LEFTPAREN: return K_LEFTPAREN;
		    case SDLK_RIGHTPAREN: return K_RIGHTPAREN;
		    case SDLK_ASTERISK: return K_ASTERISK;
		    case SDLK_PLUS: return K_PLUS;
		    case SDLK_COMMA: return K_COMMA;
		    case SDLK_MINUS: return K_MINUS;
		    case SDLK_PERIOD: return K_PERIOD;
		    case SDLK_SLASH: return K_SLASH;
		    case SDLK_0: return K_0;
		    case SDLK_1: return K_1;
		    case SDLK_2: return K_2;
		    case SDLK_3: return K_3;
		    case SDLK_4: return K_4;
		    case SDLK_5: return K_5;
		    case SDLK_6: return K_6;
		    case SDLK_7: return K_7;
		    case SDLK_8: return K_8;
		    case SDLK_9: return K_9;
		    case SDLK_COLON: return K_COLON;
		    case SDLK_SEMICOLON: return K_SEMICOLON;
		    case SDLK_LESS: return K_LESS;
		    case SDLK_EQUALS: return K_EQUALS;
		    case SDLK_GREATER: return K_GREATER;
		    case SDLK_QUESTION: return K_QUESTION;
		    case SDLK_AT: return K_AT;

		    case SDLK_LEFTBRACKET: return K_LEFTBRACKET;
		    case SDLK_BACKSLASH: return K_BACKSLASH;
		    case SDLK_RIGHTBRACKET: return K_RIGHTBRACKET;
		    case SDLK_CARET: return K_CARET;
		    case SDLK_UNDERSCORE: return K_UNDERSCORE;
		    case SDLK_BACKQUOTE: return K_BACKQUOTE;

		    case SDLK_a: return K_a;
		    case SDLK_b: return K_b;
		    case SDLK_c: return K_c;
		    case SDLK_d: return K_d;
		    case SDLK_e: return K_e;
		    case SDLK_f: return K_f;
		    case SDLK_g: return K_g;
		    case SDLK_h: return K_h;
		    case SDLK_i: return K_i;
		    case SDLK_j: return K_j;
		    case SDLK_k: return K_k;
		    case SDLK_l: return K_l;
		    case SDLK_m: return K_m;
		    case SDLK_n: return K_n;
		    case SDLK_o: return K_o;
		    case SDLK_p: return K_p;
		    case SDLK_q: return K_q;
		    case SDLK_r: return K_r;
		    case SDLK_s: return K_s;
		    case SDLK_t: return K_t;
		    case SDLK_u: return K_u;
		    case SDLK_v: return K_v;
		    case SDLK_w: return K_w;
		    case SDLK_x: return K_x;
		    case SDLK_y: return K_y;
		    case SDLK_z: return K_z;

		// Upercase keys are reported with modifier bits. Capital letters are tracked (with regards to caps lock too) as a separate modifier.

		    case SDLK_CAPSLOCK: return K_CAPSLOCK;

		    case SDLK_F1: return K_F1;
		    case SDLK_F2: return K_F2;
		    case SDLK_F3: return K_F3;
		    case SDLK_F4: return K_F4;
		    case SDLK_F5: return K_F5;
		    case SDLK_F6: return K_F6;
		    case SDLK_F7: return K_F7;
		    case SDLK_F8: return K_F8;
		    case SDLK_F9: return K_F9;
		    case SDLK_F10: return K_F10;
		    case SDLK_F11: return K_F11;
		    case SDLK_F12: return K_F12;

		    case SDLK_PRINTSCREEN: return K_PRINTSCREEN;
		    case SDLK_SCROLLLOCK: return K_SCROLLLOCK;
		    case SDLK_PAUSE: return K_PAUSE;
		    case SDLK_INSERT: return K_INSERT;
		    case SDLK_HOME: return K_HOME;
		    case SDLK_PAGEUP: return K_PAGEUP;
		    case SDLK_DELETE: return K_DELETE;
		    case SDLK_END: return K_END;
		    case SDLK_PAGEDOWN: return K_PAGEDOWN;
		    case SDLK_RIGHT: return K_RIGHT;
		    case SDLK_LEFT: return K_LEFT;
		    case SDLK_DOWN: return K_DOWN;
		    case SDLK_UP: return K_UP;

		    case SDLK_NUMLOCKCLEAR: return K_NUMLOCKCLEAR;
		    case SDLK_KP_DIVIDE: return K_KP_DIVIDE;
		    case SDLK_KP_MULTIPLY: return K_KP_MULTIPLY;
		    case SDLK_KP_MINUS: return K_KP_MINUS;
		    case SDLK_KP_PLUS: return K_KP_PLUS;
		    case SDLK_KP_ENTER: return K_KP_ENTER;
		    case SDLK_KP_1: return K_KP_1;
		    case SDLK_KP_2: return K_KP_2;
		    case SDLK_KP_3: return K_KP_3;
		    case SDLK_KP_4: return K_KP_4;
		    case SDLK_KP_5: return K_KP_5;
		    case SDLK_KP_6: return K_KP_6;
		    case SDLK_KP_7: return K_KP_7;
		    case SDLK_KP_8: return K_KP_8;
		    case SDLK_KP_9: return K_KP_9;
		    case SDLK_KP_0: return K_KP_0;
		    case SDLK_KP_PERIOD: return K_KP_PERIOD;

		    case SDLK_LCTRL: return K_LCTRL;
		    case SDLK_LSHIFT: return K_LSHIFT;
		    case SDLK_LALT: return K_LALT;
		    case SDLK_LGUI: return K_LGUI;
		    case SDLK_RCTRL: return K_RCTRL;
		    case SDLK_RSHIFT: return K_RSHIFT;
		    case SDLK_RALT: return K_RALT;
            case SDLK_RGUI: return K_RGUI;
        }
    }

    draw::canvas& window_backend::begin_frame() {
        // Compute the size of the window
        int maxx, maxy;
        SDL_GetWindowSize(window.get(), &maxx, &maxy);
        auto charsz = fnt->get_glyph_size();
        maxx /= charsz.w;
        maxy /= charsz.h;
        this->canvas = std::make_unique<draw::memory_backed_canvas>(maxx, maxy);
        return *this->canvas;
    }

    void window_backend::end_frame() {
        // Blit everything
        auto tgt = SDL_GetWindowSurface(window.get());
        auto charsz = fnt->get_glyph_size();

        SDL_FillRect(tgt, NULL, 0);

        for (size_t y = 0; y < canvas->height; ++y) {
            for (size_t x = 0; x < canvas->width; ++x) {
                auto chr = canvas->at(x, y);
                if (chr.c == ' ' && chr.br == 0 && chr.bg == 0 && chr.bb == 0) continue;
                auto tgtpos = charsz;
                tgtpos.x = x * charsz.w;
                tgtpos.y = y * charsz.h;
                auto srcpos = fnt->get_glyph_box(chr.c);

                SDL_FillRect(tgt, &tgtpos, SDL_MapRGB(tgt->format, chr.br, chr.bg, chr.bb));
                SDL_SetSurfaceColorMod(fnt_tex.get(), chr.r, chr.g, chr.b);
                SDL_BlitSurface(fnt_tex.get(), &srcpos, tgt, &tgtpos);
            }
        }
    }

    window_backend::window_backend(int dw, int dh, bitmap_font *fnt, const std::string& wt) : fnt(fnt) {
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) < 0) throw std::runtime_error("sdl failed to init");

        window.reset(SDL_CreateWindow(wt.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, dw, dh, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE));
        fnt_tex = fnt->load_font_into_memory();
    }

    void window_backend::loop() {
        SDL_UpdateWindowSurface(window.get());

        // Evolve input states
        for (auto &[_, v] : keystates) {
            v.is = evolve(v.is);
        }
        m_left = evolve(m_left);
        m_mid = evolve(m_mid);
        m_right = evolve(m_right);
        keyqueue.clear();

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
                case SDL_QUIT:
                    wants_exit = true;
                    continue;
                case SDL_KEYUP:
                case SDL_KEYDOWN:
                    {
                        key_event evt;
                        k_key kc = sdl_to_mage(e.key.keysym.sym);
                        if (kc == K_NONE) continue;
                        evt.is = e.type == SDL_KEYUP ? input_state::Released : input_state::Pressed;
                        evt.key = kc;
                        if (e.key.keysym.mod & KMOD_CAPS) evt.modifiers = evt.modifiers | KM_CAPITAL;
                        if (e.key.keysym.mod & KMOD_SHIFT) evt.modifiers = evt.modifiers | KM_SHIFT;
                        if (e.key.keysym.mod & KMOD_ALT) evt.modifiers = evt.modifiers | KM_ALT;
                        if (e.key.keysym.mod & KMOD_CTRL) evt.modifiers = evt.modifiers | KM_CTRL;
                        keyqueue.push_back(evt);
                        keystates[kc] = evt;
                    }
                    break;
                case SDL_MOUSEMOTION:
                    {
                        m_mouse_pos = {(double)e.motion.x, (double)e.motion.y};
                        m_mouse_pos /= {(double)fnt->get_glyph_size().w, (double)fnt->get_glyph_size().h};
                    }
                    break;
                case SDL_MOUSEBUTTONUP:
                case SDL_MOUSEBUTTONDOWN:
                    {
                        auto is = e.type == SDL_MOUSEBUTTONUP ? input_state::Released : input_state::Pressed;
                        switch (e.button.button) {
                            case SDL_BUTTON_LEFT: m_left = is; break;
                            case SDL_BUTTON_MIDDLE: m_mid = is; break;
                            case SDL_BUTTON_RIGHT: m_right = is; break;
                            default: break;
                        }
                    }
                default:
                    break;
            }
        }

        if (sdl_ticker == 0) {
            sdl_ticker = SDL_GetTicks();
        }
        else {
            auto prior = std::exchange(sdl_ticker, SDL_GetTicks());
            auto elapsed = sdl_ticker - prior;
            delta_t_last = elapsed / 1000.;
            if (elapsed < (1000 / tick_hz()))
                SDL_Delay((1000 / tick_hz()) - elapsed);
        }
    }

    key_event window_backend::key_state(k_key k) {
        return keystates.contains(k) ? keystates.at(k) : key_event{k};
    }

    std::vector<key_event> window_backend::key_events() {
        return keyqueue;
    }

    double window_backend::estimate_aspect_ratio() {
        auto charbox = fnt->get_glyph_size();
        return (double)charbox.w / (double)charbox.h;
    }

    window_backend::~window_backend() {
        fnt_tex.reset();
        window.reset();
        SDL_Quit();
    }
}
