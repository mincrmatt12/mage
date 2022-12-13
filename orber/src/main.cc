#include <iostream>
#include "mage/prefab/loader.h"
#include "menuscene.h"
#include "playscene.h"
#include <mage/ui_sdl/default.h>
#include <mage/asset/mgr.h>

#if GAME_BUILD_HIVES
#include <MAGEPACK.h>
#endif

int main(int argc, char ** argv) {
    std::cout << "starting orber\n";

    // Register asset paths
    mage::data::default_external_source() = &mage::asset::asset_manager::default_instance();
#if GAME_BUILD_HIVES
    mage_register_builtin_hives(mage::asset::asset_manager::default_instance());
#else
    mage::asset::asset_manager::default_instance().add_search_path(GAME_RES_DIR "lvl/", "lvl/");
    mage::asset::asset_manager::default_instance().add_search_path(GAME_RES_DIR "pfb/", "pfb/");
    mage::asset::asset_manager::default_instance().add_search_path(GAME_RES_DIR "dat/", "dat/");
#endif

    mage::asset::asset_manager::default_instance().add_converter(std::make_unique<mage::prefab::disk_prefab_adapter>());
    mage::asset::asset_manager::default_instance().add_converter(std::make_unique<mage::asset::raw_deserializer<orber::level_data::ldat>>());

    mage::ui::run_with_sdl_cfg(800, 800, "orber", [&](){
        if (argc == 2) {
            auto scene = orber::play_scene(std::string("lvl/") + argv[1]); scene.run();
        }
        else {
            auto scene = orber::menu_scene(); scene.run();
        }
    });
}
