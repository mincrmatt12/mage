#include "win.h"
#include "SDL_surface.h"

#include <SDL.h>

namespace mage::ui {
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

    window_backend::window_backend(int dw, int dh, bitmap_font *fnt) : fnt(fnt) {
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) < 0) throw std::runtime_error("sdl failed to init");

        window.reset(SDL_CreateWindow("mage", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, dw, dh, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE));
        fnt_tex = fnt->load_font_into_memory();
    }

    void window_backend::loop() {
        SDL_UpdateWindowSurface(window.get());

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
                case SDL_QUIT:
                    std::exit(0);
                default:
                    break;
            }
        }

        if (sdl_ticker == 0) {
            sdl_ticker = SDL_GetTicks();
        }
        else {
            auto elapsed = sdl_ticker - std::exchange(sdl_ticker, SDL_GetTicks());
            if (elapsed > (1000 / 20)) return;
            SDL_Delay((1000 / 20) - elapsed);
        }
    }
}
