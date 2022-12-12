#include "mgr.h"

#include <filesystem>
#include <fstream>
#include <iostream>

namespace mage::asset {
    blob asset_manager::read(const std::string &name) {
        std::cout << "opening " << name << "\n";
        // First, try and find in any binary sources
        for (const auto& hv : hives) {
            if (const auto* tgt = hv(name)) {
                return blob(tgt->ffmt, name, tgt->ptr, tgt->ptr + tgt->len);
            }
        }

        // Then, fall back to filesystem.
        for (const auto& fs_vector : search_paths) {
            if (name.starts_with(fs_vector.prefix)) {
                const auto tail = name.substr(fs_vector.prefix.size());
                auto target_path = fs_vector.disk_path / tail;
                if (std::filesystem::exists(target_path)) {
                    return blob(fs_vector.format, name, std::make_unique<std::ifstream>(target_path));
                }
            }
        }

        throw std::runtime_error("asset " + name + " not found");
    }

    void asset_manager::add_search_path(const std::filesystem::path& full_path_with_trailing_slash, const std::string& virtual_path, blob::fmt fmt) {
        search_paths.push_back(fs_record{
            .disk_path = full_path_with_trailing_slash,
            .prefix = virtual_path,
            .format = fmt
        });
    }

    void asset_manager::add_hive(const packed_asset *(*find_asset)(const std::string &)) {
        hives.push_back(find_asset);
    }

    void asset_manager::add_converter(std::unique_ptr<raw_asset_provider> &&rap) {
        std::type_index ti = rap->get_type();
        if (providers.contains(ti)) throw std::runtime_error("duplicate key in asset manager");
        providers[ti] = std::move(rap);
    }

    std::shared_ptr<const void> asset_manager::resolve_external_reference(const std::type_info &desired_type, const data::extern_ref_t &ert) {
        if (cache.contains({ert.key, desired_type})) return cache.at({ert.key, desired_type});
        auto blb = read(ert.key);
        if (providers.contains(desired_type)) {
            // DEBUG
            std::cout << "loading " << ert.key << "\n";
            try {
                auto res = providers.at(desired_type)->load_from(blb);
                cache[{ert.key, desired_type}] = res;
                return res;
            }
            catch (const data::format_error &e) {
                throw data::format_error("error in " + ert.key + ": " + e.what());
            }
        }
        return {};
    }

    asset_manager& asset_manager::default_instance() {
        static asset_manager inst;
        return inst;
    }
}
