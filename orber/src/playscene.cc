#include "playscene.h"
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
            mage::data::serializer ldr;
            auto blb = asset::asset_manager::default_instance().read(level_data_path);
            from_value_t(data, asset::load_from_blob(blb), ldr);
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

    void player_data::spawn_new_player() {
        if (player_entity) throw std::runtime_error("player already exists");

        mage::prefab::instance spawner;
        spawner.efs.push_back(player_prefab);
        spawner.name = "player";
        spawner.position = ldat.data.start_pos;

        auto player = spawner.create_entity_tree();
        parent.spawn_tree(player);
        player_entity = player.get();
        player_camera = player_entity->lookup_component<mage::draw::local_camera>();
        player_motion = player_entity->lookup_component<mage::phys::simulated_motion>();

        player_entity->position() = ldat.data.start_pos;
    }

    void player_data::draw_player_view(mage::ui::UI &ui) {
        if (player_entity) {
            ui.fill_with_scene(player_camera->get_transformed(), parent);
        }
        else {
            ui.add_text("player dead");
        }
    }

    void player_data::interact_player() {
        using namespace mage::ui;

        math::vec2 desired_velocity = 0;
        if (is_held(global_environment_cfg.input->key_state(K_s).is)) desired_velocity += {0, 0.16};
        if (is_held(global_environment_cfg.input->key_state(K_w).is)) desired_velocity += {0, -0.16};
        if (is_held(global_environment_cfg.input->key_state(K_a).is)) player_entity->angle() -= 0.05;
        if (is_held(global_environment_cfg.input->key_state(K_d).is)) player_entity->angle() += 0.05;

        player_motion->velocity = math::mat3::rotate(player_entity->angle()) * desired_velocity;
    }

    play_scene::play_scene(const std::string &level_path) {
        // Load the level data
        std::string level_defs = level_path + "/level.info"s;
        ldat = &attach_system<level_data>(level_defs, *this);
        // Load the player prefab + spawn player
        pdat = &attach_system<player_data>("pfb/player.prefab", *ldat, *this);
        // Load the level contents
        {
            std::string level_content = level_path + "/level.scene"s;
            auto blb = asset::asset_manager::default_instance().read(level_content);

            mage::data::serializer level_loader; 
            level_loader.load_from(mage::asset::load_from_blob(blb).as_subnode<mage::data::collection_node>());
            mage::prefab::load_scene(level_loader, *this);
        }
        // Setup the physics params
        attach_system<mage::phys::physics_params>(*this);
    }

    void play_scene::loop() {
        mage::ui::UI ui{mage::ui::global_environment_cfg.screen->begin_frame()};

        ui.open_vsplit(6);
        pdat->draw_player_view(ui);
        pdat->interact_player();
        ui.next_split();
        ui.add_text("Level name: ", ldat->data.level_name);
        ui.close();

        mage::ui::global_environment_cfg.screen->end_frame();
    }
}
