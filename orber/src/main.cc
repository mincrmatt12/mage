#include <iostream>
#include "mage/prefab/loader.h"
#include "menuscene.h"
#include "playscene.h"
#include <mage/ui_sdl/default.h>
#include <mage/asset/mgr.h>

int main(int argc, char ** argv) {
    std::cout << "starting orber\n";

    // Register asset paths
    mage::data::default_external_source() = &mage::asset::asset_manager::default_instance();
    mage::asset::asset_manager::default_instance().add_search_path(GAME_RES_DIR "lvl/", "lvl/");
    mage::asset::asset_manager::default_instance().add_search_path(GAME_RES_DIR "pfb/", "pfb/");
    mage::asset::asset_manager::default_instance().add_search_path(GAME_RES_DIR "dat/", "dat/");

    mage::asset::asset_manager::default_instance().add_converter(std::make_unique<mage::prefab::disk_prefab_adapter>());
    mage::asset::asset_manager::default_instance().add_converter(std::make_unique<mage::asset::raw_deserializer<orber::level_data::ldat>>());

    mage::ui::run_with_sdl_cfg(800, 800, [&](){
        if (argc == 2) {
            auto scene = orber::play_scene(std::string("lvl/") + argv[1]); scene.run();
        }
        else {
            auto scene = orber::menu_scene(); scene.run();
        }
    });
}
