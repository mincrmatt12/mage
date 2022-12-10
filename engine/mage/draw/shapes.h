#pragma once

#include "mage/draw/canvas.h"

namespace mage::draw {
	void draw_frame(draw::canvas& target, int x, int y, int w, int h);

    void draw_hline(draw::canvas &target, int y, int x0, int x1, character c);
    void draw_vline(draw::canvas &target, int x, int y0, int y1, character c);

    void draw_outline(draw::canvas &target, int x, int y, int w, int h, character c);
}
