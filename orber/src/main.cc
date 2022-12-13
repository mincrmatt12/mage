#include <iostream>

#include "mage/ui_sdl/default.h"
#include "menuscene.h"
#include "playscene.h"

#include <mage/prefab/loader.h>
#include <mage/asset/mgr.h>
#include <mage/draw/texture.h>

#if GAME_BUILD_HIVES
#include <MAGEPACK.h>
#endif

struct opts {
    bool force_disable_hive = false;
    std::string start_at_level{};
    std::string custom_levelseq{};
} opts;

void real_main() {
    if (!opts.start_at_level.empty()) {
        orber::play_scene(opts.start_at_level).run();
        return;
    }
    auto scene = !opts.custom_levelseq.empty() ? orber::menu_scene(opts.custom_levelseq) : orber::menu_scene();
    scene.run();
}

void badusage() {
    std::cerr << R"(Usage: orber [options]

Supported options:
    --force-disable-hive: forces loading assets from disk
    --level <level ID>: starts game at a given leve
    --level-path <level path>: starts game at a custom level
    --extra-root <fileystem path> <virtual path>
    --override-level-seq <virtual path>
    --custom-level-pack <custom level root, should contain levelseq, loaded at custom/>
    --custom-level <custom level root, should contain level.info, loaded internally at custom/>
)";
    std::exit(1);
}

void register_file_srcs() {
    mage::asset::asset_manager::default_instance().add_search_path(GAME_RES_DIR "lvl/", "lvl/");
    mage::asset::asset_manager::default_instance().add_search_path(GAME_RES_DIR "pfb/", "pfb/");
    mage::asset::asset_manager::default_instance().add_search_path(GAME_RES_DIR "dat/", "dat/");
}

int main(int argc, char ** argv) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg.starts_with("--")) {
            std::string flag = arg.substr(2);
            if (flag == "force-disable-hive") opts.force_disable_hive = true;
            else if (flag == "level") {
                if (i + 1 < argc) opts.start_at_level = std::string("lvl/") + argv[++i];
                else badusage();
            }
            else if (flag == "level-path") {
                if (i + 1 < argc) opts.start_at_level = argv[++i];
                else badusage();
            }
            else if (flag == "override-level-seq") {
                if (i + 1 < argc) opts.custom_levelseq = argv[++i];
                else badusage();
            }
            else if (flag == "extra-root") {
                if (i + 2 >= argc) badusage();
                auto fspath = argv[++i];
                auto virtpath = argv[++i];
                mage::asset::asset_manager::default_instance().add_search_path(fspath, virtpath);
            }
            else if (flag == "custom-level-pack") {
                if (i + 1 >= argc) badusage();
                auto fspath = argv[++i];
                mage::asset::asset_manager::default_instance().add_search_path(fspath, "custom/");
                opts.custom_levelseq = "custom/levelseq";
            }
            else if (flag == "custom-level") {
                if (i + 1 >= argc) badusage();
                auto fspath = argv[++i];
                mage::asset::asset_manager::default_instance().add_search_path(fspath, "custom/");
                opts.start_at_level = "custom";
            }
            else {
                badusage();
            }
        }
    }

    // Register asset paths
    mage::data::default_external_source() = &mage::asset::asset_manager::default_instance();
#if GAME_BUILD_HIVES
    if (!opts.force_disable_hive) mage_register_builtin_hives(mage::asset::asset_manager::default_instance());
    else register_file_srcs();
#else
    register_file_srcs();
#endif

    mage::asset::asset_manager::default_instance().add_converter(std::make_unique<mage::prefab::disk_prefab_adapter>());
    mage::asset::asset_manager::default_instance().add_converter(std::make_unique<mage::asset::raw_deserializer<orber::level_data::ldat>>());
    mage::asset::asset_manager::default_instance().add_converter(std::make_unique<mage::asset::single_deserializer<mage::draw::texture>>());

    mage::ui::run_with_sdl_cfg(800, 800, "orber", real_main);
}
