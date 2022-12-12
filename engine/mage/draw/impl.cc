#include "mage/draw/shapes.h"
#include "mage/draw/target.h"
#include "mage/ui/environment.h"
#include "renderer.h"
#include "impl.h"
#include <iostream>

namespace mage::draw {
    math::mat3 draw_scene(canvas &target, const camera &in_camera, entity::scene &scene, bool framed) {
        auto camera = in_camera;

        // Scale the camera clipping box (if requested) so that the aspect ratio is preserved. If this is not performed, the clipping box is assumed
        // to be the same aspect ratio as the viewport (which will look very weird if incorrectly set)
        if (camera.adjust_to_viewport) {
            double real_aspectratio = ((double)target.width / (double)target.height) * ui::global_environment_cfg.screen->estimate_aspect_ratio();
            if (camera.preserve_both) {
                double target_height = (1 / real_aspectratio) * camera.clipping.siz.x;
                double target_width = real_aspectratio * camera.clipping.siz.y;
                if (target_width < camera.clipping.siz.x && !camera.preserve_width) {
                    camera.preserve_width = true;
                }
                else if (target_height < camera.clipping.siz.y && camera.preserve_width) {
                    camera.preserve_width = false;
                }
            }
            if (camera.preserve_width) {
                double target_height = (1 / real_aspectratio) * camera.clipping.siz.x;
                auto delta = (target_height - camera.clipping.siz.y) / 2;
                camera.clipping.inflate({0, delta});
            }
            else {
                double target_width = real_aspectratio * camera.clipping.siz.y;
                auto delta = (target_width - camera.clipping.siz.x) / 2;
                camera.clipping.inflate({delta, 0});
            }
        }

        auto normalizing_transform = math::mat3::scale(math::vec2(target.width, target.height) / camera.clipping.siz) * math::mat3::translate(-camera.clipping.min());
        auto full_clipping_box = math::aabb({}, {(double)target.width, (double)target.height});
        auto screen_clipping_box = framed ? normalizing_transform * in_camera.clipping : full_clipping_box;
        if (framed) {
            screen_clipping_box.siz.x = int(screen_clipping_box.siz.x);
            screen_clipping_box.siz.y = int(screen_clipping_box.siz.y);
            screen_clipping_box.clip(full_clipping_box);
        }

        z_buffer height_buffer{target};
        math::aabb new_clip_box = normalizing_transform * in_camera.clipping;

        for (auto* entity : scene.get_entities_in_box(camera.world_clip_box())) {
            if (entity->is_dead()) continue;
            for (auto rend : entity->lookup_components<renderer>()) {
                bool f = false;
                auto piece_transform = camera.view_transform * entity->world_transform();
                for (auto& piece : rend->pieces) {
                    if (!piece->enabled) continue;
                    // Compute on-screen location
                    auto piece_bb = piece_transform * piece->get_bounding_box();

                    if (!camera.clipping.overlaps(piece_bb)) continue;

                    if (!f) {
                        f = true;
                        rend->events.fire(event::empty_event{});
                    }

                    piece_bb = normalizing_transform * piece_bb;
                    piece_bb = piece_bb.clip(screen_clipping_box);

                    int sx, sy, bx, by;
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
                    if (framed) {
                        bx = std::clamp<int>(bx, new_clip_box.min().x, new_clip_box.max().x - 2);
                        by = std::clamp<int>(by, new_clip_box.min().y, new_clip_box.max().y - 2);
                        sx = std::clamp<int>(sx, 0, (int)new_clip_box.max().x - 1 - bx);
                        sy = std::clamp<int>(sy, 0, (int)new_clip_box.max().y - 1 - by);
                    }
                    bx = std::clamp<int>(bx, 0, target.width - 1);
                    by = std::clamp<int>(by, 0, target.height - 1);
                    sx = std::clamp<int>(sx, 0, target.width - bx);
                    sy = std::clamp<int>(sy, 0, target.height - by);
                    if (sx == 0 || sy == 0) continue;
                    auto target_canvas = target.subcanvas(bx, by, sx, sy);
                    z_buffer_proxy target_proxy{height_buffer, (size_t)bx, (size_t)by, *target_canvas, piece->height};

                    auto onscreen_min = math::vec2(bx, by);

                    auto piece_screen_transform = (normalizing_transform * piece_transform).inverse() * math::mat3::translate(onscreen_min);
                    auto screen_piece_transform = math::mat3::translate(-onscreen_min) * normalizing_transform * piece_transform;

                    render_target tgt {
                        .texture = target_proxy,
                        .texture_map = piece_screen_transform,
                        .view_map = screen_piece_transform
                    };

                    piece->draw(tgt);
                    // dbg: show outines
                    // draw_dbg_outline(tgt.texture.underlying(), 0, 0, tgt.texture.underlying().width, tgt.texture.underlying().height);
                }
            }
        }

        if (framed) {
            draw_frame(target, new_clip_box.pos.x, new_clip_box.pos.y, new_clip_box.siz.x, new_clip_box.siz.y);
        }

        return (normalizing_transform * camera.view_transform).inverse();
    }
}
