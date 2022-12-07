#pragma once

#include <memory>
#include <SDL_render.h>
#include <SDL_video.h>
#include <SDL_render.h>

namespace mage::ui::sdl {
	template<typename Res, void (*Del)(Res *)>
	struct sdl_deleter {
		void operator()(Res * res) {
			Del(res);
		}
	};

	template<typename Res, void (*Del)(Res *)>
	using sdl_ptr = std::unique_ptr<Res, sdl_deleter<Res, Del>>;

	using win_ptr  = sdl_ptr<SDL_Window, SDL_DestroyWindow>;
	using surf_ptr = sdl_ptr<SDL_Surface, SDL_FreeSurface>;
	using tex_ptr  = sdl_ptr<SDL_Texture, SDL_DestroyTexture>;
	using rend_ptr = sdl_ptr<SDL_Renderer, SDL_DestroyRenderer>;
};
