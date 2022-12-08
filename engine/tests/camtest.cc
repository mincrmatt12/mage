#include "mage/draw/camera.h"
#include "mage/draw/canvas.h"
#include "mage/draw/renderer.h"
#include "mage/draw/impl.h"
#include "mage/phys/motion.h"
#include "mage/math/aabb.h"
#include "mage/math/mat.h"
#include <mage/ui_sdl/default.h>
#include "mage/ui/environment.h"
#include "mage/ui_ncurses/default.h"
#include <mage/entity/scene.h>

auto make_box(mage::math::vec2 siz, mage::draw::character c) {
    auto ent = std::make_shared<mage::entity::entity>();
    auto aabb = mage::math::aabb(-siz/2, siz);
    auto * renderer = ent->create_component<mage::draw::renderer>();
    renderer->add_renderable(std::make_shared<mage::draw::fill_renderable>(aabb, c));
    auto * collidable = ent->create_component<mage::collide::collidable>();
    collidable->add_collider(mage::collide::collider(aabb));
    return ent;
}

struct test_scene : mage::entity::scene {
    test_scene() {
        attach_system<mage::phys::physics_params>(*this);
    }

    void loop() override {
        ++ticks;

        if (mage::ui::global_environment_cfg.input->supports_key_held()) {
            desired_velocity = 0;
            if (mage::ui::is_held(mage::ui::global_environment_cfg.input->key_state(mage::ui::K_d).is)) desired_velocity += {0.15, 0};
            if (mage::ui::is_held(mage::ui::global_environment_cfg.input->key_state(mage::ui::K_a).is)) desired_velocity += {-0.15, 0};
            if (mage::ui::is_held(mage::ui::global_environment_cfg.input->key_state(mage::ui::K_s).is)) desired_velocity += {0, 0.15};
            if (mage::ui::is_held(mage::ui::global_environment_cfg.input->key_state(mage::ui::K_w).is)) desired_velocity += {0, -0.15};
            if (mage::ui::is_held(mage::ui::global_environment_cfg.input->key_state(mage::ui::K_q).is)) lc->get_parent_entity()->angle() += 0.03;
            if (mage::ui::is_held(mage::ui::global_environment_cfg.input->key_state(mage::ui::K_e).is)) lc->get_parent_entity()->angle() -= 0.03;
        }
        else {
            if (mage::ui::global_environment_cfg.input->key_state(mage::ui::K_d).is == mage::ui::input_state::Pressed) desired_velocity = {0.15, 0};
            if (mage::ui::global_environment_cfg.input->key_state(mage::ui::K_a).is == mage::ui::input_state::Pressed) desired_velocity = {-0.15, 0};
            if (mage::ui::global_environment_cfg.input->key_state(mage::ui::K_s).is == mage::ui::input_state::Pressed) desired_velocity = {0, 0.15};
            if (mage::ui::global_environment_cfg.input->key_state(mage::ui::K_w).is == mage::ui::input_state::Pressed) desired_velocity = {0, -0.15};
            if (mage::ui::global_environment_cfg.input->key_state(mage::ui::K_q).is == mage::ui::input_state::Pressed) lc->get_parent_entity()->angle() += 0.1;
            if (mage::ui::global_environment_cfg.input->key_state(mage::ui::K_e).is == mage::ui::input_state::Pressed) lc->get_parent_entity()->angle() -= 0.1;
        }
        
        pm->velocity = mage::math::mat3::rotate(lc->get_parent_entity()->angle()) * desired_velocity;

        auto& frame = mage::ui::global_environment_cfg.screen->begin_frame();
        mage::draw::draw_scene(frame, lc->get_transformed(), *this);

        mage::ui::global_environment_cfg.screen->end_frame();
    };

    mage::phys::simulated_motion * pm;
    mage::draw::local_camera * lc;

    mage::math::vec2 desired_velocity;

    int ticks = 0;
};

void game() {
    test_scene ts;

    auto wall1 = make_box({4, 2}, {.c = '#', .r = 0xff, .g=0x77, .b=0x77});
    auto wall2 = make_box({4, 2}, {.c = '#', .r = 0xff, .g=0x77, .b=0x77});
    auto wall3 = make_box({2, 4}, {.c = '|', .r = 0x77, .g=0x77, .b=0xff});
    auto wall4 = make_box({1, 6}, {.c = '/', .r = 0x77, .g=0x77, .b=0xff, .bg=0x33});

    wall1->lookup_component<mage::draw::renderer>()->set_all_height(10);
    wall2->lookup_component<mage::draw::renderer>()->set_all_height(10);
    wall3->lookup_component<mage::draw::renderer>()->set_all_height(10);
    wall4->lookup_component<mage::draw::renderer>()->set_all_height(-10);
    wall4->lookup_component<mage::collide::collidable>()->get_colliders().front().layer = -1;

    wall1->position() = {0, 0};
    wall2->position() = {0, -6};
    wall3->position() = {5, -1};
    wall4->position() = {-8, -1};

    ts.spawn(std::move(wall1));
    ts.spawn(std::move(wall2));
    ts.spawn(std::move(wall3));
    ts.spawn(std::move(wall4));

    auto test_2 = std::make_shared<mage::entity::entity>();
    auto * rend2 = test_2->create_component<mage::draw::renderer>();
    auto box2 = mage::math::aabb(mage::math::vec2(-1, -1), mage::math::vec2(2, 2));
    rend2->add_renderable(std::make_shared<mage::draw::fill_renderable>(box2, mage::draw::character{'.'}));
    test_2->position() = {-5, -5};
    auto * mover = test_2->create_component<mage::phys::simulated_motion>();
    auto * collidable2 = test_2->create_component<mage::collide::collidable>();
    collidable2->add_collider(mage::collide::collider(box2));
    mover->response = std::make_shared<mage::phys::slide_response>();
    auto * lc = test_2->create_component<mage::draw::local_camera>();
    lc->referencing.clipping = {{-5, -5}, {10, 10}};

    ts.pm = mover;
    ts.lc = lc;

    ts.spawn(std::move(test_2));
    
    ts.run();
}

int main(int argc, char ** argv) {
    if (argc != 2 || *argv[1] != 'c')
        mage::ui::run_with_sdl_cfg(800, 800, game);
    else 
        mage::ui::run_with_terminal_cfg(game);
}
