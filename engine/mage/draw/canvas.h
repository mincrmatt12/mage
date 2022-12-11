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
		bool m{true}; // Mask field: not used by the normal draw methods (other than blit)
					  // but used by texture handling code.

		MAKE_POD_FRIEND_LOADER(character,
			POD_FIELD(c),
			POD_OPT_FIELD(r),
			POD_OPT_FIELD(g),
			POD_OPT_FIELD(b),
			POD_OPT_FIELD(br),
			POD_OPT_FIELD(bg),
			POD_OPT_FIELD(bb),
			POD_OPT_FIELD(m)
		);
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

	// Helper to deal with height
	struct z_buffer {
		z_buffer(size_t wid, size_t hgt) : width(wid), height(hgt), data(new int16_t[wid*hgt]) {
			std::fill(data.get(), data.get() + (wid*hgt), INT16_MIN);
		}
		z_buffer(const canvas& from) : z_buffer(from.width, from.height) {};

		int16_t& at(size_t x, size_t y) {
			return data[x + y*width];
		}
		int16_t  at(size_t x, size_t y) const {
			return data[x + y*width];
		}

		const size_t width, height;
	private:
		std::unique_ptr<int16_t[]> data;
	};

	struct z_buffer_proxy {
		z_buffer_proxy(z_buffer& parent, size_t x, size_t y, canvas& tgt, int16_t draw_hgt) :
			x(x), y(y), draw_hgt(draw_hgt), target(tgt), buf(parent) {}

		character & at(size_t x, size_t y) {
			junk = target.at(x, y);
			if (buf.at(this->x + x, this->y + y) > draw_hgt) return junk;
			buf.at(this->x + x, this->y + y) = draw_hgt;
			return target.at(x, y);
		}
		const character & at(size_t x, size_t y) const {
			return target.at(x, y);
		}

		int16_t height(size_t x, size_t y) const {
			return buf.at(this->x + x, this->y + y);
		}

		// Use with caution: doesn't take into account the heights (use if you want to fill
		// for example)
		canvas& underlying() {
			return target;
		}
	private:
		const size_t x, y;
		const int16_t draw_hgt;
		canvas& target;
		z_buffer& buf;
		character junk;
	};
};
