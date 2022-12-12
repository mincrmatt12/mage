#include <iostream>
#include <string>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <memory>
#include <regex>
#include <fstream>

auto TEMPLATE_H = R"(#pragma once
// Auto generated font file for :name:

#include "mage/ui_sdl/font.h"

namespace mage::ui {
    extern uint8_t :name:_font_data[:binsz:];

    using font_:name: = static_bitmap_font<:charwid:, :charhgt:, 16, :name:_font_data>;
}
)";

auto TEMPLATE_CC_1 = R"(#include <stdint.h>

namespace mage::ui {
    uint8_t :name:_font_data[:binsz:] = {
        )";

auto TEMPLATE_CC_2 = R"(
    };
})";

std::regex name_mat{":name:"};
std::regex binsz_mat{":binsz:"};
std::regex charwid_mat{":charwid:"};
std::regex charhgt_mat{":charhgt:"};

using namespace std::string_literals;

int main(int argc, char ** argv) {
    struct {
        char * fname;
        int wid;
        int hgt;
        char * name;
        char * stem;
    } opts;
    if (argc != 6) {
        std::cerr << "Usage: " << argv[0] << " TTF WID HGT NAME OUTSTEM\n";
        return 1;
    }

    opts.fname = argv[1];
    opts.wid = std::atoi(argv[2]);
    opts.hgt = std::atoi(argv[3]);
    opts.name = argv[4];
    opts.stem = argv[5];

    // Load font

    FT_Library lib{};
    if (FT_Init_FreeType(&lib)) {
        std::cerr << "FT failed to init\n";
        return 2;
    }
    
    FT_Face face{};
    if (FT_New_Face(lib, opts.fname, 0, &face)) {
        std::cerr << "FT failed to load face\n";
        return 2;
    }

    FT_Set_Pixel_Sizes(face, 0, opts.hgt);

    // Setup output grid.
    auto binsz = opts.hgt * (opts.wid * 16) / 8 * (256 / 16);
    std::unique_ptr<uint8_t[]> output_grid{new uint8_t[binsz]{}};

    auto plot = [&](int x, int y, bool v) {
        auto &V = (output_grid.get())[(x / 8) + (y * (opts.wid * 16) / 8)];
        if (v) V |=  (1 << (x % 8));
        else   V &= ~(1 << (x % 8));
    };

    for (int c = 0; c < 256; ++c) {
        if (FT_Load_Glyph(face, FT_Get_Char_Index(face, c), FT_LOAD_RENDER | FT_LOAD_TARGET_MONO)) continue;
    
        int row = (c / 16) * opts.hgt;
        int col = (c % 16) * opts.wid;

        // Check to make sure the character will fit inside the bounding box
        {
            int minx = face->glyph->metrics.horiBearingX >> 6;
            int maxx = minx + (face->glyph->bitmap.width);
            int miny = (face->size->metrics.ascender - face->glyph->metrics.horiBearingY) >> 6;
            int maxy = miny + face->glyph->bitmap.rows;

            if (minx < 0) {
                maxx -= minx;
                minx = 0;
            }

            if (maxx > opts.wid) {
                std::cerr << "WARN: character " << c << " is too wide in " << opts.name << " (" << minx << " " << maxx << ")\n";
                continue;
            }
            if (miny < 0 || maxy > opts.hgt) {
                std::cerr << "WARN: character " << c << " is too tall in " << opts.name << " (" << miny << " " << maxy << ")\n";
                continue;
            }

            auto * bit_data = face->glyph->bitmap.buffer;

            for (int y0 = 0; y0 < face->glyph->bitmap.rows; ++y0) {
                for (int x0 = 0; x0 < face->glyph->bitmap.width; ++x0) {
                    plot(col + minx + x0, row + miny + y0, (bit_data[x0 / 8] & (1 << (7 - (x0 % 8)))) ? true : false);
                }
                bit_data += face->glyph->bitmap.pitch;
            }
        }
    }

    FT_Done_Face(face);
    FT_Done_FreeType(lib);

    // Output data
    auto fill_in = [&](std::ostream& os, const char * dat){
        std::string repl = dat;
        repl = std::regex_replace(repl, name_mat, opts.name);
        repl = std::regex_replace(repl, binsz_mat, std::to_string(binsz));
        repl = std::regex_replace(repl, charwid_mat, std::to_string(opts.wid));
        repl = std::regex_replace(repl, charhgt_mat, std::to_string(opts.hgt));
        os << repl;
    };

    {
        std::ofstream hdr{opts.stem + ".h"s};
        if (!hdr) return 1;
        fill_in(hdr, TEMPLATE_H);
        hdr.flush();
        hdr.close();
    }
    {
        std::ofstream cc{opts.stem + ".cc"s};
        fill_in(cc, TEMPLATE_CC_1);
        for (int i = 0; i < binsz; ++i) {
            if (i % 32 == 0 && i != 0) cc << "\n\t\t";
            if (i != 0) cc << ',';
            cc << (int)output_grid[i];
        }
        fill_in(cc, TEMPLATE_CC_2);
        cc.flush();
        cc.close();
    }

    return 0;
}
