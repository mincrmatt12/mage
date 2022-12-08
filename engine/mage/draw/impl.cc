#include "mage/draw/shapes.h"
#include "mage/draw/target.h"
#include "renderer.h"
#include "impl.h"

namespace mage::draw {
    void draw_scene(canvas &target, const camera &camera, entity::scene &scene) {
        auto normalizing_transform = math::mat3::scale(math::vec2(target.width, target.height) / camera.clipping.siz) * math::mat3::translate(-camera.clipping.min());
        auto screen_clipping_box = math::aabb({}, {(double)target.width, (double)target.height});

        z_buffer height_buffer{target};

        for (auto* entity : scene.get_entities_in_box(camera.world_clip_box())) {
            auto rend = entity->lookup_component<renderer>();
            if (!rend) continue;
            for (auto& piece : rend->pieces) {
                // Compute on-screen location
                auto piece_transform = camera.view_transform * entity->world_transform();
                auto piece_bb = piece_transform * piece->get_bounding_box();

                if (!camera.clipping.overlaps(piece_bb)) continue;

                piece_bb = normalizing_transform * piece_bb;
                piece_bb = piece_bb.clip(screen_clipping_box);

                auto piece_screen_transform = (normalizing_transform * piece_transform).inverse() * math::mat3::translate(piece_bb.min());
                auto screen_piece_transform = math::mat3::translate(-piece_bb.min()) * normalizing_transform * piece_transform;
                size_t sx, sy, bx, by;
                switch (piece->get_rounding_mode()) {
                    case renderable::rounding_mode::PreserveSize:
                        sx = std::round(piece_bb.siz.x);
                        sy = std::round(piece_bb.siz.y);
                        bx = std::round(piece_bb.min().x);
                        by = std::round(piece_bb.min().y);
                        break;
                    case renderable::rounding_mode::PreservePosition:
                        bx = std::round(piece_bb.min().x);
                        by = std::round(piece_bb.min().y);
                        sx = std::round(piece_bb.max().x) - bx;
                        sy = std::round(piece_bb.max().y) - by;
                        break;
                }
                sx = std::min(sx, target.width - bx - 1);
                sy = std::min(sy, target.height - by - 1);
                if (sx == 0 || sy == 0) continue;
                auto target_canvas = target.subcanvas(bx, by, sx, sy);
                z_buffer_proxy target_proxy{height_buffer, bx, by, *target_canvas, piece->height};

                // TODO: handle rounding modes
                render_target tgt {
                    .texture = target_proxy,
                    .texture_map = piece_screen_transform,
                    .view_map = screen_piece_transform
                };

                piece->draw(tgt);
                // dbg: show outines
                //draw_dbg_outline(tgt.texture, 0, 0, tgt.texture.width, tgt.texture.height);
            }
        }
    }
}
