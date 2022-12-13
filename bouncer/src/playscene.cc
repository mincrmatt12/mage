#include "playscene.h"
#include "mage/event/free.h"
#include "mage/ui/kcode.h"
#include <iostream>
#include <mage/data/plain.h>
#include <mage/ui/environment.h>
#include <mage/prefab/loader.h>
#include <mage/prefab/primitives.h>
#include <mage/asset/mgr.h>

using namespace std::string_literals;
namespace asset = mage::asset;

namespace bouncer {
    level_data::level_data(const std::string& level_data_path, scene& parent) : game_system(parent) {
        try {
            data = *asset::asset_manager::default_instance().load<ldat>(level_data_path);
        }
        catch (std::runtime_error& e) {
            throw std::runtime_error("failed to load level data "s + e.what());
        }

        camera.clipping = data.camera_view_box;
    }

    player_data::player_data(const level_data& level_dat, scene& parent) : game_system(parent), ldat(level_dat) {
        player_prefab = asset::asset_manager::default_instance().load<mage::prefab::entity_factory>(player_prefab_path);
        parent.entity_removed().register_handler(*this);

        spawn_new_player();
    }

    void player_data::spawn_new_player() {
        if (player_entity) {
            player_entity->kill();
        }

        mage::prefab::instance spawner;
        spawner.efs.push_back(player_prefab);
        spawner.name = "player";
        spawner.position = ldat.ldata().start_pos;

        auto player = spawner.create_entity_tree();
        parent.spawn_tree(player);
        player_entity = player.get();
        player_motion = player_entity->lookup_component<mage::phys::simulated_motion>();

        player_entity->position() = ldat.ldata().start_pos;
    }

    void player_data::on(const evt::killed_event &e) {
        if (e.ent == player_entity) player_entity = nullptr;   
    }

    void level_data::draw_level_view(mage::ui::UI &ui) {
        ui.fill_with_scene_framed(camera, parent);
    }

    void player_data::interact_player(mage::ui::UI& ui) {
        if (!player_entity) return;

        using namespace mage::ui;

        //auto dt = global_environment_cfg.timebase->delta_t_seconds();

        if (global_environment_cfg.input->mouse_button(mage::ui::M_LEFT) == mage::ui::input_state::Pressed) {
            tdat->spawn_ball(ui.viewport_to_world(global_environment_cfg.input->mouse_pos()));
        }
    }

    void teleball_controller::on(const level_restarted_event &e) {
        balls_used = 0;
        allowed_to_spawn_at = -100;
        m_last_spawn_failed = false;
    }

    play_scene::play_scene(const std::string &level_path) : level_path(level_path) {
        // Load the level data
        std::string level_defs = level_path + "/level.info"s;
        ldat = &attach_system<level_data>(level_defs, *this);
        // Load the player prefab + spawn player
        pdat = &attach_system<player_data>(*ldat, *this);
        // Setup the physics params
        auto& ppms = attach_system<mage::phys::physics_params>(*this);
        ppms.gravity = math::vec2(0, 12);
        // Setup teleball params
        tdat = &attach_system<teleball_controller>(*pdat, *ldat, *this);
        pdat->set_teleball_controller(tdat);
        // Load level
        load_level();
        // Attach events
        pdat->level_completed().register_handler(*this);
        pdat->level_failed().register_handler(*this);
    }

    void play_scene::try_dbg_reload_level() {
        auto priorpos = pdat->get_player() ? pdat->get_player()->position() : ldat->ldata().start_pos;
        auto priorangle = pdat->get_player() ? pdat->get_player()->angle() : 0;
        // kill all entites
        for (const auto& eptr : get_entities()) {
            eptr->kill();
        }
        this->garbage_collect_entities();
        try {
            mage::asset::asset_manager::default_instance().reset_cache();
            load_level();
            pdat->spawn_new_player();
            pdat->get_player()->position() = priorpos;
            pdat->get_player()->angle() = priorangle;

            state = StatePlaying;
        }
        catch (const std::exception &e) {
            state = StateLevelFailedToLoad;
            last_error_message = e.what();
        }
    }
    
    void player_data::teleball_hit(const math::vec2& pos) {
        get_player()->position() = pos;
        player_motion->reset_gravity();
    }

    void teleball_controller::spawn_ball(math::vec2 clicked_world_pos) {
        if (balls_used >= ldat.ldata().max_moves) {
            return;
        }
        if (allowed_to_spawn_at > parent.seconds_since_start()) return;
        auto new_ball = asset::asset_manager::default_instance().load<mage::prefab::entity_factory>(teleball_path)->complete_build();
        auto raw_disp = (clicked_world_pos - pdat.get_player()->world_position());
        auto disp = raw_disp.normalize();
            
        new_ball->position() = pdat.get_player()->world_position() + disp * 1.8;
        new_ball->lookup_component<mage::phys::simulated_motion>()->velocity = disp * 9;
        parent.spawn_tree(new_ball);

        // Check if ball is immediately in collision

        if (!new_ball->lookup_component<mage::collide::collidable>()->get_intersecting_collidables().empty()) {
            new_ball->position() = pdat.get_player()->world_position() + disp;
            if (!new_ball->lookup_component<mage::collide::collidable>()->get_intersecting_collidables().empty()) {
                m_last_spawn_failed = true;
                // Immediately kill off the entity and don't use the ball.
                new_ball->kill();
                return;
            }
        }
        m_last_spawn_failed = false;

        ++balls_used;
        allowed_to_spawn_at = parent.seconds_since_start() + 0.2;

        // Add a handler to clean up the ball if the level restarts
        auto weak_ball = new_ball->weak_from_this();
        ldat.level_restarted().register_handler(*mage::event::make_one_time_handler<level_restarted_event>([weak_ball](auto){
            if (auto a = weak_ball.lock()) a->kill();
        }));
    }

    void play_scene::loop() {
        using namespace mage::ui;

        UI ui{global_environment_cfg.screen->begin_frame()};

        if (!ui.require_size(80, 25)) {
            global_environment_cfg.screen->end_frame();
            return;
        }

        switch (state) {
            case StateLevelFailedToLoad:
                ui.add_text("Level failed to load!");
                ui.add_text(last_error_message);
                ui.next_line();
                ui.add_text("[shift+R] to retry");

                this->ticking_entities = false;

                if (const auto &ks = global_environment_cfg.input->key_state(K_r); ks.shift() && ks.is == input_state::Pressed) {
                    try_dbg_reload_level();
                }

                global_environment_cfg.screen->end_frame();
                return;
            default:
                break;
        }

        ui.open_vsplit(6);
        ldat->draw_level_view(ui);
        if (state == StatePlaying) pdat->interact_player(ui);
        ui.next_split();
        ui.add_text("Level name: ", ldat->ldata().level_name);
        ui.same_line(); ui.hright();
        ui.add_text("Par: ", ldat->ldata().par_moves);
        // Show the teleball states
        if (tdat->out_of_balls()) {
            ui.set_text_fg(0xff, 0xaa, 0xaa);
            ui.add_text("Out of moves!");
            ui.set_text_fg(0xff, 0xff, 0xff);
            ui.same_line(); 
            ui.hcenter();
            ui.add_center_text("[q] to retry");
        }
        else ui.add_text("Moves remaining: ", tdat->balls_left());
        if (!tdat->out_of_balls() && tdat->last_spawn_failed()) {
            ui.add_text("Can't spawn ball there!");
        }
        //if (pdat->get_player()) ui.add_text("Player pos: ", pdat->get_player()->position().x, " ", pdat->get_player()->position().y);
        if (state == StatePlaying && is_held(global_environment_cfg.input->mouse_button(mage::ui::M_RIGHT))) {
            auto mp = ui.viewport_to_world(global_environment_cfg.input->mouse_pos());
            ui.add_text("Mouse pos: ", mp.x, "; ", mp.y);
        }
        ui.close();

        switch (state) {
            case StatePaused:
                {
                    ui.open_centred(55, 6);
                    ui.hcenter();
                    ui.add_center_text("<paused>");
                    ui.next_line();
                    ui.hcenter(); ui.add_center_text("[esc] exits [click] fires [enter] unpauses");
                    ui.hcenter(); ui.add_center_text("[q] restarts level");
                    ui.close();
                    if (global_environment_cfg.input->key_state(K_RETURN).is == input_state::Pressed) state = StatePlaying;
                    if (global_environment_cfg.input->key_state(mage::ui::K_ESCAPE).is == input_state::Pressed) level_exited = true;
                }
                break;
            case StateFailed:
                {
                    ui.open_centred(45, 8);
                    ui.hcenter();
                    ui.set_text_fg(0xff, 0x77, 0x77);
                    ui.add_center_text("Level failed!");
                    ui.set_text_fg(0xff, 0xff, 0xff);
                    ui.add_text(fail_message);
                    ui.next_line();
                    ui.add_text("* press [enter] to retry");
                    ui.add_text("* press [esc] to exit");
                    ui.close();

                    if (global_environment_cfg.input->key_state(K_RETURN).is == input_state::Pressed) {
                        state = StatePlaying;
                        ldat->reset_level_state();
                        pdat->spawn_new_player();
                    }
                    if (global_environment_cfg.input->key_state(mage::ui::K_ESCAPE).is == input_state::Pressed) level_exited = true;
                }
                break;
            case StateFinished:
                {
                    ui.open_centred(45, 8);
                    ui.hcenter();
                    if (!tdat->under_par()) ui.set_text_fg(0x77, 0xff, 0x77);
                    else ui.set_text_fg(0x77, 0x88, 0xff);
                    ui.add_center_text(tdat->under_par() ? "Under par!" : "Level completed!");
                    ui.set_text_fg(0xff, 0xff, 0xff);
                    ui.next_line();
                    ui.hcenter();
                    ui.add_center_text("You: ", tdat->moves_taken(), "  Par: ", ldat->ldata().par_moves);
                    ui.next_line();
                    ui.add_text("* press [r] to retry");
                    ui.add_text("* press [enter] to advance");
                    ui.close();

                    if (global_environment_cfg.input->key_state(K_RETURN).is == input_state::Pressed) {
                        level_won = true;
                    }
                    else if (global_environment_cfg.input->key_state(K_r).is == input_state::Pressed) {
                        state = StatePlaying;
                        ldat->reset_level_state();
                        pdat->spawn_new_player();
                    }
                }
                break;
            case StatePlaying:
                {
                    // DEBUG: allow reloading the level
                    if (const auto &ks = global_environment_cfg.input->key_state(K_r); ks.shift() && ks.is == input_state::Pressed) {
                        try_dbg_reload_level();
                    }
                    else if (global_environment_cfg.input->key_state(K_q).is == input_state::Pressed) {
                        state = StatePlaying;
                        ldat->reset_level_state();
                        pdat->spawn_new_player();
                    }

                    // Allow pausing
                    else if (global_environment_cfg.input->key_state(K_ESCAPE).is == input_state::Pressed) state = StatePaused;
                }
            default:
                break;
        }

        this->ticking_entities = state == StatePlaying;

        global_environment_cfg.screen->end_frame();
    }

    void play_scene::load_level() {
        // Load the level contents
        {
            std::string level_content = level_path + "/level.scene"s;
            auto blb = asset::asset_manager::default_instance().read(level_content);

            mage::data::serializer level_loader; 
            level_loader.load_from(mage::asset::load_from_blob(blb).as_subnode<mage::data::collection_node>());
            mage::prefab::load_scene(level_loader, *this);
        }
        ldat->create_borders();
        ldat->reset_level_state();
    }

    void play_scene::on(const level_completed_event &e) {
        state = StateFinished;
    }

    void play_scene::on(const level_failed_event &e) {
        state = StateFailed;
        fail_message = e.get_message();
    }

    void level_data::create_borders() {
        auto pt = mage::prefab::border_collision::params_t{};
        pt.around_box = data.camera_view_box;
        mage::prefab::instance is = {
            .efs = {std::make_shared<mage::prefab::border_collision>(pt)}
        };
        parent.spawn_tree(is.create_entity_tree());
    }

    teleball_controller::teleball_controller(player_data& pdat, level_data& ldat, scene& parent) : game_system(parent), pdat(pdat), ldat(ldat) {
        ldat.level_restarted().register_handler(*this);
    }
}
