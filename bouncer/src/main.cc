#include <iostream>

#include "playscene.h"

#include <mage/prefab/loader.h>
#include <mage/ui_sdl/default.h>
#include <mage/asset/mgr.h>
#include <mage/draw/texture.h>

int main(int argc, char ** argv) {
    if (argc != 2) {
        std::cerr << "Usage: bouncer LEVELNAME\n";
        return 2;
    }

    std::cout << "starting bouncer\n";

    // Register asset paths
    mage::data::default_external_source() = &mage::asset::asset_manager::default_instance();
    mage::asset::asset_manager::default_instance().add_search_path(GAME_RES_DIR "lvl/", "lvl/");
    mage::asset::asset_manager::default_instance().add_search_path(GAME_RES_DIR "pfb/", "pfb/");
    mage::asset::asset_manager::default_instance().add_search_path(GAME_RES_DIR "tex/", "tex/");

    mage::asset::asset_manager::default_instance().add_converter(std::make_unique<mage::prefab::disk_prefab_adapter>());
    mage::asset::asset_manager::default_instance().add_converter(std::make_unique<mage::asset::raw_deserializer<bouncer::level_data::ldat>>());
    mage::asset::asset_manager::default_instance().add_converter(std::make_unique<mage::asset::single_deserializer<mage::draw::texture>>());

    std::string level_path = "lvl/" + std::string(argv[1]);
    mage::ui::run_with_sdl_cfg(800, 800, [&](){
        auto scene = bouncer::play_scene(level_path);
        scene.run();
        if (scene.did_win()) {
            std::cout << "you win\n";
        }
    });
}
