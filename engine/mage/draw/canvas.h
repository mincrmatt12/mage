#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mage/math/vec.h>

namespace mage::draw {
	struct character {
		char c = ' ';
		uint8_t r{0xff};
		uint8_t g{0xff};
		uint8_t b{0xff};
		uint8_t br{};
		uint8_t bg{};
		uint8_t bb{};
	};

	// A canvas is a rectangular non-owning span of character+attribute data used to place stuff onto the screen.
	struct canvas {
		virtual ~canvas() {};
		canvas(size_t w, size_t h) : width(w), height(h) {}

		const size_t width, height;

		bool contains(ssize_t x, ssize_t y) const noexcept {
			return x >= 0 && x < width && y >= 0 && y < height;
		}
		bool contains(math::ivec2 pos) const noexcept {
			return contains(pos.x, pos.y);
		}

		virtual character& at(size_t x, size_t y) = 0;
		character& at(math::ivec2 pos) {
			return at(pos.x, pos.y);
		}
		virtual const character& at(size_t x, size_t y) const = 0;
		const character& at(math::ivec2 pos) const {
			return at(pos.x, pos.y);
		}
		
		size_t size() const {
			return width*height;
		}

		std::unique_ptr<canvas> subcanvas(size_t x, size_t y, size_t w, size_t h);
		void blit(const canvas& other);
		void fill(character other);

	protected:
		virtual std::unique_ptr<canvas> do_subcanvas(size_t x, size_t y, size_t w, size_t h);
		virtual void do_blit(const canvas& other);
		virtual void do_fill(character other);
	};

	struct basic_subcanvas : canvas {
		basic_subcanvas(canvas& p, size_t x, size_t y, size_t w, size_t h) : canvas(w, h), parent(p), x(x), y(y) {}

		character & at(size_t x, size_t y) override {
			return parent.at(this->x+x, this->y+y);
		}
		const character & at(size_t x, size_t y) const override {
			return parent.at(this->x+x, this->y+y);
		}
	private:
		canvas& parent;
		const size_t x, y;
	};

	struct memory_backed_canvas : canvas {
		memory_backed_canvas(size_t w, size_t h) : canvas(w, h),
			data(new character[w*h]) {};

		character & at(size_t x, size_t y) override {
			return data[x + y*width];
		}
		const character & at(size_t x, size_t y) const override {
			return data[x + y*width];
		}

	protected:
		std::unique_ptr<canvas> do_subcanvas(size_t x, size_t y, size_t w, size_t h) override;
		void do_fill(character other) override;

	private:
		std::unique_ptr<character[]> data;
	};

	struct memory_backed_subcanvas : canvas {
		memory_backed_subcanvas(character * data, size_t stride, size_t w, size_t h) :
			canvas(w, h), data(data), stride(stride) {};
		
		character & at(size_t x, size_t y) override {
			return data[x + y*stride];
		}
		const character & at(size_t x, size_t y) const override {
			return data[x + y*stride];
		}
	private:
		character * data;
		const size_t stride;
	};
};
