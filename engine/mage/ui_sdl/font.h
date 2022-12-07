#pragma once

#include <SDL_pixels.h>
#include "wrappers.h"

namespace mage::ui {
	// Type that wraps a specific font. Each type may be a different font, but that's not a strict requirement.
	struct bitmap_font {
		virtual ~bitmap_font();
		// Load the font from rodata (or wherever) into a new sdl surface. The surface MUST be palleted such that pallete colour 0 is foreground and 1 is background
		// The default colours set do not matter.
		virtual sdl::surf_ptr load_font_into_memory() const = 0;
		// Return the region of the texture that corresponds to this character
		virtual SDL_Rect      get_glyph_box(char c) const = 0; // Even if the character is not supported, this should still return _some_ region of the texture.

		virtual SDL_Rect      get_glyph_size() const = 0; // Return a rectangle with aribtrary positioning corresponding to the size of a single glyph.
	};

	template<size_t CharWidth, size_t CharHeight, size_t RowSize, uint8_t Data[((CharWidth * RowSize) / 8) * CharHeight * (256 / RowSize)]>
	struct static_bitmap_font : bitmap_font {
		constexpr static inline size_t texture_width = CharWidth * RowSize;
		constexpr static inline size_t texture_height = CharHeight * (256 / RowSize);

		sdl::surf_ptr load_font_into_memory() const override {
			// Make a blank surface
			auto surf = sdl::surf_ptr(SDL_CreateRGBSurface(0, texture_width, texture_height, 8, 0, 0, 0, 0));
			// Setup basic colours
			SDL_Color def[2] {
				{.r = 0xff, .g = 0xff, .b = 0xff, .a = 0xff},
				{.r = 0x00, .g = 0x00, .b = 0x00, .a = 0x00}
			};
			if (SDL_SetPaletteColors(surf->format->palette, def, 0, 2)) throw std::runtime_error("couldn't set colours");
			SDL_LockSurface(surf.get());
			uint8_t * pixdat = (uint8_t *)surf->pixels;
			for (size_t prow = 0; prow < texture_height; ++prow) {
				for (size_t pcol = 0; pcol < texture_width; ++pcol) {
					uint8_t color = (Data[(pcol / 8) + prow * (texture_width / 8) ] & (1 << (pcol % 8))) ? 0 : 1;
					pixdat[prow * surf->pitch + pcol] = color;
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
