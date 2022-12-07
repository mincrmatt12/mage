#include "mage/draw/camera.h"
#include "mage/draw/canvas.h"
#include "mage/draw/renderer.h"
#include "mage/draw/impl.h"
#include "mage/phys/motion.h"
#include "mage/math/aabb.h"
#include "mage/math/mat.h"
#include <mage/ui_ncurses/default.h>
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
    test_scene() {
        attach_system<mage::phys::physics_params>(*this);
    }

    void loop() override {
        ++ticks;
        auto& frame = mage::ui::global_environment_cfg.screen->begin_frame();
        mage::draw::camera testcamera{
            .view_transform = mage::math::mat3::rotate(0.0),
            .clipping = mage::math::aabb(mage::math::vec2(-15, -10), mage::math::vec2(30, 20))
        };

        mage::draw::draw_scene(frame, testcamera, *this);

        mage::ui::global_environment_cfg.screen->end_frame();
    };

    int ticks = 0;
};

int main() {
    mage::ui::run_with_terminal_cfg([](){
        test_scene ts;
        auto test_1 = std::make_shared<mage::entity::entity>();
        auto * rend = test_1->create_component<mage::draw::renderer>();
        auto box1 = mage::math::aabb(mage::math::vec2(-2, -1), mage::math::vec2(4, 2));
        rend->add_renderable(std::make_shared<half_renderable>(box1, mage::draw::character{'#'}, mage::draw::character{'Q'}));
        auto * collidable = test_1->create_component<mage::collide::collidable>();
        collidable->add_collider(mage::collide::collider(box1));
        ts.spawn(std::move(test_1));

        auto test_2 = std::make_shared<mage::entity::entity>();
        auto * rend2 = test_2->create_component<mage::draw::renderer>();
        auto box2 = mage::math::aabb(mage::math::vec2(-1, -1), mage::math::vec2(2, 2));
        rend2->add_renderable(std::make_shared<mage::draw::fill_renderable>(box2, mage::draw::character{'.'}));
        test_2->position() = {-5, -5};
        auto * mover = test_2->create_component<mage::phys::simulated_motion>();
        mover->velocity = mage::math::vec2(0.3, 0.2) * 0.8;
        auto * collidable2 = test_2->create_component<mage::collide::collidable>();
        collidable2->add_collider(mage::collide::collider(box2));
        mover->response = std::make_shared<mage::phys::slide_response>();
        ts.spawn(std::move(test_2));
        
        ts.run();
    });
}
