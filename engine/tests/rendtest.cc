#include "mage/draw/camera.h"
#include "mage/draw/canvas.h"
#include "mage/draw/renderer.h"
#include "mage/draw/impl.h"
#include "mage/math/aabb.h"
#include "mage/math/mat.h"
#include "mage/ui_sdl/default.h"
#include "mage/ui/environment.h"
#include <mage/entity/scene.h>

struct half_renderable : mage::draw::renderable {
    mage::math::aabb box;
    mage::draw::character content[2];

    half_renderable(const mage::math::aabb& box, mage::draw::character c, mage::draw::character c2) : box(box), content{c, c2} {}

    void draw(mage::draw::render_target &into) override {into.draw_texture_mapped(box, [&](const mage::math::vec2& o){
            return o.x + o.y < 0.75 ? content[0] : content[1];
    });}
    mage::math::aabb get_bounding_box() const override {return box;}
};

struct test_scene : mage::entity::scene {
    void loop() override {
        ++ticks;
        auto& frame = mage::ui::global_environment_cfg.screen->begin_frame();
        double zoom = cos(ticks / 10.) + 2.5;
        mage::draw::camera testcamera{
            .view_transform = mage::math::mat3::rotate(ticks / 40.) * mage::math::mat3::scale(zoom) * mage::math::mat3::translate(mage::math::vec2(-sin(ticks / 15.) * 5, 0)),
            .clipping = mage::math::aabb(mage::math::vec2(-20, -20), mage::math::vec2(40, 40))
        };

        mage::draw::draw_scene(frame, testcamera, *this);

        mage::ui::global_environment_cfg.screen->end_frame();
    };

    int ticks = 0;
};

int main() {
    mage::ui::run_with_sdl_cfg(800, 800, [](){
        test_scene ts;
        auto test_1 = std::make_shared<mage::entity::entity>();
        auto * rend = test_1->create_component<mage::draw::renderer>();
        rend->add_renderable(std::make_shared<half_renderable>(mage::math::aabb(mage::math::vec2(-2, -1), mage::math::vec2(4, 2)), mage::draw::character{.c = '#', .bb = 0xff}, mage::draw::character{.c = 'Q', .r = 0xaa, .g=0xaa, .b=0xaa}));
        rend->add_renderable(std::make_shared<mage::draw::fill_renderable>(mage::math::aabb(mage::math::vec2(-6, -2), mage::math::vec2(2, 2)), mage::draw::character{.c='.', .r=0xff, .g=0xaa, .b=0xaa}));
        ts.spawn(std::move(test_1));
        ts.run();
    });
}
