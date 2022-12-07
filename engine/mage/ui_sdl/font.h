#pragma once

#include <SDL_pixels.h>
#include "SDL_blendmode.h"
#include "SDL_surface.h"
#include "wrappers.h"

namespace mage::ui {
	// Type that wraps a specific font. Each type may be a different font, but that's not a strict requirement.
	struct bitmap_font {
		virtual ~bitmap_font() {};
		// Load the font from rodata (or wherever) into a new sdl surface. The surface should have transparency so that blitting can work properly.
		// The default colours set do not matter.
		virtual sdl::surf_ptr load_font_into_memory() const = 0;
		// Return the region of the texture that corresponds to this character
		virtual SDL_Rect      get_glyph_box(char c) const = 0; // Even if the character is not supported, this should still return _some_ region of the texture.

		virtual SDL_Rect      get_glyph_size() const = 0; // Return a rectangle with aribtrary positioning corresponding to the size of a single glyph.
	};

	template<int CharWidth, int CharHeight, int RowSize, uint8_t Data[((CharWidth * RowSize) / 8) * CharHeight * (256 / RowSize)]>
	struct static_bitmap_font : bitmap_font {
		constexpr static inline int texture_width = CharWidth * RowSize;
		constexpr static inline int texture_height = CharHeight * (256 / RowSize);

		sdl::surf_ptr load_font_into_memory() const override {
			// Make a blank surface
			auto surf = sdl::surf_ptr(SDL_CreateRGBSurface(0, texture_width, texture_height, 32, 
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
						0xff000000, 0x00ff0000, 0x0000ff00, 0x000000ff
#else
						0x000000ff, 0x0000ff00, 0x00ff0000, 0xff000000
#endif
			));
			// Setup basic colours
			uint32_t def[2] {
				SDL_MapRGBA(surf->format, 0xff, 0xff, 0xff, 0xff),
				SDL_MapRGBA(surf->format, 0x00, 0x00, 0x00, 0x00)
			};
			SDL_LockSurface(surf.get());
			uint32_t * pixdat = (uint32_t *)surf->pixels;
			for (int prow = 0; prow < texture_height; ++prow) {
				for (int pcol = 0; pcol < texture_width; ++pcol) {
					uint8_t color = (Data[(pcol / 8) + prow * (texture_width / 8) ] & (1 << (pcol % 8))) ? 0 : 1;
					pixdat[prow * surf->pitch / sizeof(uint32_t) + pcol] = def[color];
				}
			}
			SDL_UnlockSurface(surf.get());
			return surf;
		}

		SDL_Rect get_glyph_size() const override {
			return {
				.x = 0,
				.y = 0,
				.w = CharWidth,
				.h = CharHeight
			};
		}

		SDL_Rect get_glyph_box(char c) const override {
			uint8_t idx = (uint8_t)c;
			return {
				.x = (idx % RowSize) * CharWidth,
				.y = (idx / RowSize) * CharHeight,
				.w = CharWidth,
				.h = CharHeight
			};
		}
	};
}
