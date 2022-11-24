#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

namespace mage::draw {
	struct character {
		char c;
		uint8_t r;
		uint8_t g;
		uint8_t b;
		uint32_t attributes;
	};

	// A canvas is a rectangular non-owning span of character+attribute data used to place stuff onto the screen.
	struct canvas {
		virtual ~canvas() {};
		canvas(size_t w, size_t h) : width(w), height(h) {}

		const size_t width, height;

		virtual character& at(size_t x, size_t y) = 0;
		virtual const character& at(size_t x, size_t y) const = 0;

		virtual std::unique_ptr<canvas> subcanvas(size_t x, size_t y, size_t w, size_t h);
		virtual void blit(const canvas& other);
		virtual void fill(character other);
	};
};
