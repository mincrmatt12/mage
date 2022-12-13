#include "canvas.h"

namespace mage::draw {
    std::unique_ptr<canvas> canvas::subcanvas(size_t x, size_t y, size_t w, size_t h) {
        if (x + w > width || y + h > height) {
            throw std::range_error("out of range subcanvas");
        }
        return do_subcanvas(x, y, w, h);
    }

    void canvas::blit(const canvas& other) {
        if (other.width != width || other.height != height) throw std::range_error("cannot blit mismatching canvases");
        do_blit(other);
    }

    void canvas::fill(character other) {
        do_fill(other);
    }

    void canvas::do_fill(character other) {
        for (size_t y = 0; y < height; ++y)
            for (size_t x = 0; x < width; ++x)
                at(x, y) = other;
    }

    void canvas::do_blit(const canvas& other) {
        for (size_t y = 0; y < height; ++y)
            for (size_t x = 0; x < width; ++x) {
                auto t = other.at(x, y);
                if (!t.m) continue;
                at(x, y) = other.at(x, y);
            }
    }

    std::unique_ptr<canvas> canvas::do_subcanvas(size_t x, size_t y, size_t w, size_t h) {
        return std::make_unique<basic_subcanvas>(*this, x, y, w, h);
    }

    std::unique_ptr<canvas> memory_backed_canvas::do_subcanvas(size_t x, size_t y, size_t w, size_t h) {
        return std::make_unique<memory_backed_subcanvas>(data.get() + x + y*width, width, w, h);
    }

    std::unique_ptr<canvas> memory_backed_subcanvas::do_subcanvas(size_t x, size_t y, size_t w, size_t h) {
        return std::make_unique<memory_backed_subcanvas>(data + x + y*stride, stride, w, h);
    }

    void memory_backed_canvas::do_fill(character c) {
        std::fill_n(data.get(), size(), c);
    }
}
