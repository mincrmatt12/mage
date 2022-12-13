#pragma once

#include "mage/draw/canvas.h"

namespace mage::draw {
	// Helpers for drawing simple shapes.

	// Draw a frame in the target at the given coordinates. Offscreen contents will be clipped properly.
	void draw_frame(draw::canvas& target, int x, int y, int w, int h);

	// Draw a horizontal line in the frame.
    void draw_hline(draw::canvas &target, int y, int x0, int x1, character c);
	// Draw a vertical line in the frame.
    void draw_vline(draw::canvas &target, int x, int y0, int y1, character c);

	// Draw a frame in the target filled entirely with the given character. Useful for "damage borders".
    void draw_outline(draw::canvas &target, int x, int y, int w, int h, character c);
}
