#include "shapes.h"

namespace mage::draw {
    void draw_vline(draw::canvas &target, int x, int y0, int y1, character c) {
        if (x < 0 || x >= target.width) return;
        y0 = std::max(0, y0);
        y1 = std::min<int>(y1, target.height);
        for (int y = y0; y < y1; ++y) target.at(x, y) = c;
    }

    void draw_hline(draw::canvas &target, int y, int x0, int x1, character c) {
        if (y < 0 || y >= target.height) return;
        x0 = std::max(0, x0);
        x1 = std::min<int>(x1, target.width);
        for (int x = x0; x < x1; ++x) target.at(x, y) = c;
    }

    void draw_frame(draw::canvas &target, int x, int y, int w, int h) {
        draw_vline(target, x, y, y + h, character{'|'});
        draw_vline(target, x + w - 1, y, y + h, character{'|'});
        draw_hline(target, y, x, x + w, character{'-'});
        draw_hline(target, y + h - 1, x, x + w, character{'-'});
        if (target.contains(x, y)) target.at(x, y) = character{'+'};
        if (target.contains(x+w-1, y)) target.at(x+w-1, y) = character{'+'};
        if (target.contains(x, y+h-1)) target.at(x, y+h-1) = character{'+'};
        if (target.contains(x+w-1, y+h-1)) target.at(x+w-1, y+h-1) = character{'+'};
    }

    void draw_outline(draw::canvas &target, int x, int y, int w, int h, character c) {
        draw_vline(target, x, y, y + h, c);
        draw_vline(target, x + w - 1, y, y + h, c);
        draw_hline(target, y, x, x + w, c);
        draw_hline(target, y + h - 1, x, x + w, c);
    }
}
