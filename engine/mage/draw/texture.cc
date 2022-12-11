#include "texture.h"
#include "mage/data/format.h"

namespace mage::draw {
    raw_texture::raw_texture(const canvas& c) {
        cnvs = std::make_shared<memory_backed_canvas>(c.width, c.height);
        cnvs->blit(c);
    }

    math::ivec2 data_dimension(const std::vector<std::string>& dat) {
        int height = dat.size();
        int width = dat.at(0).size();
        for (const auto& y : dat) {
            if (y.size() != width) throw data::format_error("mismatching lengths for tex data");
        }
        return {width, height};
    }

    memory_backed_canvas monochrome_texture::params_t::build() const {
        auto dims = data_dimension(data);
        auto res = memory_backed_canvas(dims.x, dims.y);
        res.fill(color);
        int x = 0, y = 0;
        for (const auto& row : data) {
            x = 0;
            for (char c : row) {
                if (mask && c == mask_char) res.at(x, y).m = false;
                else res.at(x, y).c = c;
                ++x;
            }
            ++y;
        }
        return res;
    }

    memory_backed_canvas paletted_texture::params_t::build() const {
        auto dims = data_dimension(data);
        auto res = memory_backed_canvas(dims.x, dims.y);
        int x = 0, y = 0;
        for (const auto& row : data) {
            x = 0;
            for (char c : row) {
                if (mask && c == mask_char) res.at(x, y).m = false;
                else {
                    char p = palette[y][x];
                    if (p < 'a' || p > 'z') throw data::format_error("invalid char in palette at " + std::to_string(x) + ", " + std::to_string(y));
                    res.at(x, y) = colors.at(p - 'a');
                    res.at(x, y).c = c;
                }
                ++x;
            }
            ++y;
        }
        return res;
    }

    memory_backed_canvas map_texture::params_t::build() const {
        auto res = memory_backed_canvas(width, height);
        res.fill(fill);
        for (const auto& cl : data) {
            res.at(cl.x, cl.y) = cl.c;
        }
        return res;
    }

    auto mon_t_serz = data::register_serializable<monochrome_texture, texture>("mage::draw::monochrome_texture");
    auto map_t_serz = data::register_serializable<map_texture, texture>("mage::draw::map_texture");
    auto pal_t_serz = data::register_serializable<paletted_texture, texture>("mage::draw::paletted_texture");
}
