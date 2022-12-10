#include "mage/draw/camera.h"
#include "mage/draw/canvas.h"
#include "mage/draw/renderer.h"
#include "mage/draw/impl.h"
#include "mage/phys/motion.h"
#include "mage/math/aabb.h"
#include "mage/math/mat.h"
#include <mage/ui_sdl/default.h>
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
        auto& pp = attach_system<mage::phys::physics_params>(*this);
        pp.gravity = {0, 0.2};
    }

    void loop() override {
        ++ticks;

        if (mage::ui::global_environment_cfg.input->supports_key_held()) {
            pm->velocity = 0;
            if (mage::ui::is_held(mage::ui::global_environment_cfg.input->key_state(mage::ui::K_d).is)) pm->velocity += {1, 0};
            if (mage::ui::is_held(mage::ui::global_environment_cfg.input->key_state(mage::ui::K_a).is)) pm->velocity += {-1, 0};
            if (mage::ui::is_held(mage::ui::global_environment_cfg.input->key_state(mage::ui::K_s).is)) pm->velocity += {0, 1};
            if (mage::ui::is_held(mage::ui::global_environment_cfg.input->key_state(mage::ui::K_w).is)) pm->velocity += {0, -1};
        }
        else {
            if (mage::ui::global_environment_cfg.input->key_state(mage::ui::K_d).is == mage::ui::input_state::Pressed) pm->velocity = {1, 0};
            if (mage::ui::global_environment_cfg.input->key_state(mage::ui::K_a).is == mage::ui::input_state::Pressed) pm->velocity = {-1, 0};
            if (mage::ui::global_environment_cfg.input->key_state(mage::ui::K_w).is == mage::ui::input_state::Pressed) pm->velocity = {0, 1};
            if (mage::ui::global_environment_cfg.input->key_state(mage::ui::K_s).is == mage::ui::input_state::Pressed) pm->velocity = {0, -1};
        }
        auto& frame = mage::ui::global_environment_cfg.screen->begin_frame();
        mage::draw::camera testcamera{
            .view_transform = mage::math::mat3::rotate(0.2),
            .clipping = mage::math::aabb(mage::math::vec2(-8, -8), mage::math::vec2(16, 16))
        };

        mage::draw::draw_scene(frame, testcamera, *this);

        mage::ui::global_environment_cfg.screen->end_frame();
    };

    mage::phys::simulated_motion * pm;

    int ticks = 0;
};

int main() {
    mage::ui::run_with_sdl_cfg(800, 800, [](){
        test_scene ts;
        auto test_1 = std::make_shared<mage::entity::entity>();
        auto * rend = test_1->create_component<mage::draw::renderer>();
        auto box1 = mage::math::aabb(mage::math::vec2(-2, -1), mage::math::vec2(4, 2));
        rend->add_renderable(std::make_shared<half_renderable>(box1, mage::draw::character{'#'}, mage::draw::character{'Q'}));
        auto * collidable = test_1->create_component<mage::collide::collidable>();
        collidable->add_collider(mage::collide::collider(box1));
        ts.spawn(std::move(test_1));

        rend->set_all_height(10);

        auto test_2 = std::make_shared<mage::entity::entity>();
        auto * rend2 = test_2->create_component<mage::draw::renderer>();
        auto box2 = mage::math::aabb(mage::math::vec2(-1, -1), mage::math::vec2(2, 2));
        rend2->add_renderable(std::make_shared<mage::draw::fill_renderable>(box2, mage::draw::character{'.'}));
        test_2->position() = {-5, -5};
        auto * mover = test_2->create_component<mage::phys::simulated_motion>();
        mover->velocity = mage::math::vec2();
        auto * collidable2 = test_2->create_component<mage::collide::collidable>();
        collidable2->add_collider(mage::collide::collider(box2));
        mover->response = std::make_shared<mage::phys::bounce_response>();
        mover->has_gravity = true;
        ts.spawn(std::move(test_2));

        ts.pm = mover;
        
        ts.run();
    });
}
