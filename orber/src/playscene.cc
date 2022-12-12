#include "playscene.h"
#include "mage/ui/kcode.h"
#include "orb.h"
#include <iostream>
#include <mage/data/plain.h>
#include <mage/ui/environment.h>
#include <mage/prefab/loader.h>
#include <mage/asset/mgr.h>

using namespace std::string_literals;
namespace asset = mage::asset;

namespace orber {
    level_data::level_data(const std::string& level_data_path, scene& parent) : game_system(parent) {
        try {
            data = *asset::asset_manager::default_instance().load<ldat>(level_data_path);
        }
        catch (std::runtime_error& e) {
            throw std::runtime_error("failed to load level data "s + e.what());
        }
    }

    player_data::player_data(const std::string& player_prefab_path, const level_data& level_dat, scene& parent) : game_system(parent), ldat(level_dat) {
        player_prefab = asset::asset_manager::default_instance().load<mage::prefab::entity_factory>(player_prefab_path);
        parent.entity_removed().register_handler(*this);

        spawn_new_player();
    }

    void player_data::spawn_new_player(bool kill_existing) {
        if (player_entity) {
            if (!kill_existing) throw std::runtime_error("player already exists");
            player_entity->kill();
        }

        mage::prefab::instance spawner;
        spawner.efs.push_back(player_prefab);
        spawner.name = "player";
        spawner.position = ldat.data.start_pos;
        spawner.angle = ldat.data.start_ang;

        auto player = spawner.create_entity_tree();
        parent.spawn_tree(player);
        player_entity = player.get();
        player_camera = player_entity->lookup_component<mage::draw::local_camera>();
        player_motion = player_entity->lookup_component<mage::phys::simulated_motion>();

        player_entity->killed().register_handler(*this);

        health = 3;
        will_be_vulnerable_at = -1000;
        time_elapsed = 0;
    }

    void player_data::tick_timer() {
        time_elapsed += mage::ui::global_environment_cfg.timebase->delta_t_seconds();
        if (time_elapsed >= ldat.data.time_limit) {
            kill_the_player(player_died_event::ReasonTime);
        }
    }

    void player_data::on(const evt::killed_event &e) {
        if (e.ent == player_entity) player_entity = nullptr;   
    }

    void player_data::draw_player_view(mage::ui::UI &ui) {
        if (player_entity) {
            ui.fill_with_scene(last_known_camera = player_camera->get_transformed(), parent);
            if (will_be_vulnerable_at > parent.seconds_since_start()) ui.highlight_outline(0xff, 0x33, 0x33);
        }
        else {
            ui.fill_with_scene(last_known_camera, parent);
        }
    }

    void player_data::interact_player() {
        if (!player_entity) return;

        using namespace mage::ui;

        auto dt = global_environment_cfg.timebase->delta_t_seconds();

        math::vec2 desired_velocity = 0;
        if (is_held(global_environment_cfg.input->key_state(K_s).is)) desired_velocity += {0, 9};
        if (is_held(global_environment_cfg.input->key_state(K_w).is)) desired_velocity += {0, -9};
        if (is_held(global_environment_cfg.input->key_state(K_a).is)) player_entity->angle() -= dt * 2;
        if (is_held(global_environment_cfg.input->key_state(K_d).is)) player_entity->angle() += dt * 2;

        player_motion->velocity = math::mat3::rotate(player_entity->angle()) * desired_velocity;
    }

    play_scene::play_scene(const std::string &level_path) : level_path(level_path) {
        // Load the level data
        std::string level_defs = level_path + "/level.info"s;
        ldat = &attach_system<level_data>(level_defs, *this);
        // Load the player prefab + spawn player
        pdat = &attach_system<player_data>("pfb/player.prefab", *ldat, *this);
        // Setup the physics params
        attach_system<mage::phys::physics_params>(*this);
        // Load level
        load_level();
        // Attach events
        ldat->level_completed().register_handler(*this);
        pdat->player_died().register_handler(*this);
    }

    bool player_data::damage_player(int for_points, bool instakill) {
        // invulnerable
        if (parent.seconds_since_start() <= will_be_vulnerable_at) return false;
        will_be_vulnerable_at = parent.seconds_since_start() + 0.15;
        if (instakill) {
            kill_the_player();
        }
        else {
            health -= for_points;
        }
        if (health <= 0) kill_the_player();
        return true;
    }

    void player_data::kill_the_player(player_died_event::reason r) {
        if (!player_entity) return;
        player_entity->kill();
        events.fire(player_died_event{r});
    }

    void play_scene::try_dbg_reload_level() {
        auto priorpos = pdat->get_player() ? pdat->get_player()->position() : ldat->data.start_pos;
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
        pdat->draw_player_view(ui);
        if (state == StatePlaying) pdat->interact_player();
        ui.next_split();
        ui.add_text("Level name: ", ldat->data.level_name);
        ui.add_text("Collected: ", ldat->total_orbs_collected(), "/", ldat->number_of_orbs_in_level());
        ui.same_line(); ui.tab(20); ui.add_text("Health: ", pdat->player_health(), "/", 3); ui.tab(40); ui.add_text("Time left: ", (int)(ldat->data.time_limit - pdat->time_taken()));
        // DEBUG: show the position
        if (pdat->get_player()) ui.add_text("Player pos: ", pdat->get_player()->position().x, " ", pdat->get_player()->position().y);
        ui.add_text("DT: ", global_environment_cfg.timebase->delta_t_seconds());
        ui.close();

        switch (state) {
            case StatePaused:
                {
                    ui.open_centred(45, 5);
                    ui.hcenter();
                    ui.add_center_text("<paused>");
                    ui.next_line();
                    ui.hcenter();
                    ui.add_center_text("[esc] exits [wasd] moves [enter] unpauses");
                    ui.close();
                    if (global_environment_cfg.input->key_state(K_RETURN).is == input_state::Pressed) state = StatePlaying;
                    if (global_environment_cfg.input->key_state(mage::ui::K_ESCAPE).is == input_state::Pressed) level_exited = true;
                }
                break;
            case StateDead:
                {
                    ui.open_centred(55, 10);
                    ui.hcenter();
                    ui.set_text_fg(0xff, 0x77, 0x77);
                    ui.add_center_text(death_message);
                    ui.set_text_fg(0xff, 0xff, 0xff);
                    ui.next_line();
                    ui.add_text("* press [enter] to retry");
                    ui.add_text("* press [esc] to exit");
                    ui.close();

                    if (global_environment_cfg.input->key_state(K_RETURN).is == input_state::Pressed) {
                        state = StatePlaying;
                        ldat->reset_level_state(level_restarted_event::ReasonDeath);
                        pdat->spawn_new_player(false);
                    }
                    else if (global_environment_cfg.input->key_state(K_ESCAPE).is == input_state::Pressed) {
                        level_exited = true;
                    }
                }
                break;
            case StateFinished:
                {
                    ui.open_centred(45, 8);
                    ui.hcenter();
                    ui.set_text_fg(0x77, 0x88, 0xff);
                    ui.add_center_text("Level completed!");
                    ui.set_text_fg(0xff, 0xff, 0xff);
                    ui.next_line();
                    ui.add_text("You took ", pdat->time_taken(), " seconds.");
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
                        pdat->spawn_new_player(true);
                    }
                }
                break;
            case StatePlaying:
                {
                    // DEBUG: allow reloading the level
                    if (const auto &ks = global_environment_cfg.input->key_state(K_r); ks.shift() && ks.is == input_state::Pressed) {
                        try_dbg_reload_level();
                    }

                    // Allow pausing
                    else if (global_environment_cfg.input->key_state(K_ESCAPE).is == input_state::Pressed) state = StatePaused;
                    // DEBUG: allow kill
                    else if (global_environment_cfg.input->key_state(K_k).is == input_state::Pressed) {
                        pdat->damage_player(1, false);
                    }

                    pdat->tick_timer();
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
        ldat->reset_level_state();
    }

    void play_scene::on(const level_completed_event &e) {
        state = StateFinished;
    }

    void play_scene::on(const player_died_event &e) {
        state = StateDead;
        death_message = e.death_message();
    }

    void level_data::reset_level_state(level_restarted_event::reason rsn) {
        events.fire(level_restarted_event{rsn});
        // Re-evaluate number of orbs
        orb_count = 0;
        collected_orbs = 0;
        bonus_orb = 0;

        for (auto& ent : parent.get_entities()) {
            if (ent->is_alive() && ent->lookup_component<orb>()) ++orb_count;
        }
    }

    void level_data::on_orb_collected() {
        ++collected_orbs;
        events.fire(orb_collected_event{});
    }
} 
