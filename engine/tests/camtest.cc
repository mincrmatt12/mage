#include "mage/draw/camera.h"
#include "mage/draw/canvas.h"
#include "mage/draw/renderer.h"
#include "mage/draw/impl.h"
#include "mage/phys/motion.h"
#include "mage/math/aabb.h"
#include "mage/math/mat.h"
#include <mage/ui_sdl/default.h>
#include "mage/prefab/loader.h"
#include "mage/prefab/prefab.h"
#include "mage/ui/environment.h"
#include "mage/ui/ui.h"
#include "mage/ui_ncurses/default.h"
#include "mage/ui_sdl/font_vga914.h"
#include <mage/entity/scene.h>
#include <mage/data/plain.h>
#include <fstream>

auto make_box(mage::math::vec2 siz, mage::draw::character c) {
    auto ent = std::make_shared<mage::entity::entity>();
    auto aabb = mage::math::aabb(-siz/2, siz);
    auto * renderer = ent->create_component<mage::draw::renderer>();
    renderer->add_renderable(std::make_shared<mage::draw::fill_renderable>(aabb, c));
    auto * collidable = ent->create_component<mage::collide::collidable>();
    collidable->add_collider(mage::collide::collider(aabb));
    return ent;
}

struct test_behvaiour : mage::entity::component, mage::event::handler<mage::phys::evt::collided_event> {
    void on_attach() override {
        get_parent_entity()->run_once_spawned([&](mage::entity::entity *s){
            auto mover = s->lookup_component<mage::phys::simulated_motion>();
            auto resp = std::make_shared<mage::phys::event_response>();
            resp->base = mover->response;
            resp->collided().register_handler(*this);
            mover->response = resp;
        });
    }

    void on(const mage::phys::evt::collided_event &e) override {
        --remaining;
        if (remaining == 0) get_parent_entity()->kill();
    }
    
    int remaining = 10;

    using params_t = mage::data::empty_params;
    static std::shared_ptr<test_behvaiour> create_from_params(const params_t&, mage::data::serializer&) {
        return std::make_shared<test_behvaiour>();
    }
};

struct test_scene : mage::entity::scene {
    test_scene() {
        attach_system<mage::phys::physics_params>(*this);
    }

    void loop() override {
        ++ticks;

        if (mage::ui::global_environment_cfg.input->supports_key_held()) {
            desired_velocity = 0;
            if (mage::ui::is_held(mage::ui::global_environment_cfg.input->key_state(mage::ui::K_d).is)) desired_velocity += {0.13, 0};
            if (mage::ui::is_held(mage::ui::global_environment_cfg.input->key_state(mage::ui::K_a).is)) desired_velocity += {-0.13, 0};
            if (mage::ui::is_held(mage::ui::global_environment_cfg.input->key_state(mage::ui::K_s).is)) desired_velocity += {0, 0.13};
            if (mage::ui::is_held(mage::ui::global_environment_cfg.input->key_state(mage::ui::K_w).is)) desired_velocity += {0, -0.13};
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

        if (mage::ui::global_environment_cfg.input->key_state(mage::ui::K_m).is == mage::ui::input_state::Pressed) show_minimap = !show_minimap;
        
        pm->velocity = mage::math::mat3::rotate(lc->get_parent_entity()->angle()) * desired_velocity;

        {
            mage::ui::UI ui{mage::ui::global_environment_cfg.screen->begin_frame()};

            mage::draw::camera testcam{
                .clipping = mage::math::aabb{{-9, -9}, {18, 18}}
            };

            ui.open_vsplit(6);
            ui.open_hsplit(ui.get_pane_size().x / 2 - 4);
            ui.fill_with_scene(lc->get_transformed(), *this);
            ui.next_split();
            if (show_minimap) ui.fill_with_scene(testcam, *this);
            else ui.add_text("not showing minimap");
            ui.close();
            ui.next_split();
            ui.add_text("Test!");
            auto bbox = pm->get_parent_entity()->world_transform() * pm->get_parent_entity()->get_bounding_box();
            ui.add_text("box.min.x: ", bbox.min().x);
            ui.tab(30);
            ui.add_text("box.max.x: ", bbox.max().x);
            ui.add_text("box.min.y: ", bbox.min().y);
            ui.tab(30);
            ui.add_text("box.max.y: ", bbox.max().y);
            ui.close();
        }

        mage::ui::global_environment_cfg.screen->end_frame();
    };

    mage::phys::simulated_motion * pm;
    mage::draw::local_camera * lc;

    mage::math::vec2 desired_velocity;

    int ticks = 0;
    bool show_minimap = true;
};

static const char * fname = "camtest.scene";
static const char * fname2 = "player.prefab";

void game() {
    test_scene ts;

    {
        std::ifstream ifs{fname};
        auto colnode = mage::data::read_from_text(ifs);
        mage::data::serializer level_loader; level_loader.load_from(colnode.as_subnode<mage::data::collection_node>());
        mage::prefab::load_scene(level_loader, ts);
    }

    {
        std::ifstream ifs{fname2};
        auto colnode = mage::data::read_from_text(ifs);
        mage::data::serializer pfb_loader; pfb_loader.load_from(colnode.as_subnode<mage::data::collection_node>());

        std::shared_ptr<mage::prefab::instance> pfb;
        pfb_loader.for_all_loaded<mage::prefab::instance>([&](const auto& p){
            if (pfb) return;
            pfb = p;
        });

        auto player = pfb->load_into_scene(ts);
        player->position() = {-7, -7};

        ts.pm = player->lookup_component<mage::phys::simulated_motion>();
        ts.lc = player->lookup_component<mage::draw::local_camera>();
    }
    
    ts.run();
}

int main(int argc, char ** argv) {
    if (argc >= 3) fname = argv[2];
    if (argc >= 4) fname2 = argv[3];
    if (argc < 2 || *argv[1] != 'c')
        mage::ui::run_with_sdl_cfg(800, 800, game);
    else 
        mage::ui::run_with_terminal_cfg(game);
}
