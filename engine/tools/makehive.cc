#include <iomanip>
#include <iostream>
#include <fstream>
#include <map>
#include <string>
#include <filesystem>
#include <vector>

namespace fs = std::filesystem;

struct file_record {
    std::string format_code;
    std::string normalized_name;
    fs::path    disk_path;
    int unique_code;
};

struct hive_record {
    std::vector<file_record> files;
    std::string hive_path;
    int unique_code;
};

std::vector<hive_record> options;
std::string result_path;

void parse_arguments(int argc, char ** argv) {
    if (argc < 3 || argc % 2 != 1) {
        std::cerr << "Usage: makehive [out file] [root path] [file records...]\n";
        std::exit(1);
    }
    result_path = argv[1];
    fs::path root_path = argv[2];

    std::map<std::string, hive_record> hives;
    int code_id = 0;
    
    for (int i = 3; i < argc; i += 2) {
        fs::path target_path = argv[i];
        std::string format_code = argv[i+1];

        auto relative_path = target_path.lexically_relative(root_path).lexically_normal();
        if (relative_path.relative_path().empty()) {
            std::cerr << "Cannot use file not in hive: " << relative_path << "\n";
            std::exit(1);
        }
        auto dir = *relative_path.begin();
        auto rest = relative_path.lexically_relative(dir);

        hives[dir.string()].hive_path = dir.string() + "/";
        hives[dir.string()].files.push_back({
            .format_code = format_code,
            .normalized_name = rest,
            .disk_path = target_path,
            .unique_code = code_id++
        });
    }

    code_id = 0;
    for (auto& [_, v] : hives) {
        options.emplace_back(std::move(v));
        options.back().unique_code = code_id++;
    }
}

// Preamble of generated code.
auto TEMPLATE_H = R"(#pragma once
// Auto generated hive for :game:
#include <mage/asset/mgr.h>

void mage_register_builtin_hives(mage::asset::asset_manager& mgr);
)";

auto TEMPLATE_CC_1 = R"(#include <mage/asset/mgr.h>
#include <mage/asset/pack.h>

namespace {
// Begin hive records
)";

auto TEMPLATE_CC_2 = R"(
// End hive records
}

void mage_register_builtin_hives(mage::asset::asset_manager& mgr) {
    mgr.add_hive(&hv_hives::find_asset);
}
)";

void load_and_add_file(const file_record& f, std::ofstream& out_cc) {
    out_cc << "const uint8_t hv_file_" << f.unique_code << "[] = {" << "\n";
    std::ifstream to_read{f.disk_path, std::ios::binary | std::ios::in};
    for (auto c = to_read.get(); c != std::char_traits<char>::eof(); c = to_read.get()) {
        out_cc << (int)c << ",";
    }
    out_cc << "\n};\nconst ::mage::asset::packed_asset hv_asset_" << f.unique_code << " = {\n.ptr = hv_file_" << f.unique_code << ",\n.len = sizeof(hv_file_" << f.unique_code << "),\n.name = " << std::quoted(f.normalized_name) << ",\n.ffmt = ::mage::asset::blob::" << f.format_code << "\n};\n";
}

void add_hive_record(const hive_record& hv, std::ofstream& out_cc) {
    out_cc << "::mage::asset::hive<&hv_name_" << hv.unique_code;
    for (const auto& f : hv.files) {
        out_cc << ",&hv_asset_" << f.unique_code;
    }
    out_cc << ">";
}

void add_hives(std::ofstream& out_cc) {
    for (const auto& h : options) {
        out_cc << "const char * const hv_name_" << h.unique_code << " = " << std::quoted(h.hive_path) << ";\n";
    }
    out_cc << "using hv_hives = ::mage::asset::hive_container<";
    bool fir = true;
    for (const auto& h : options) {
        if (fir) fir = false;
        else out_cc << ",";
        add_hive_record(h, out_cc);
    }
    out_cc << ">;\n";
}

int main(int argc, char ** argv) {
    // Write header file
    if (argc == 2) {
        std::ofstream of{argv[1]};
        if (!of) return 1;
        of << TEMPLATE_H;
        of.flush();
        of.close();
        return 0;
    }
    parse_arguments(argc, argv);

    std::ofstream of{result_path};
    if (!of) return 1;
    of << TEMPLATE_CC_1;

    for (const auto& hv : options) {
        for (const auto& fls : hv.files) load_and_add_file(fls, of);
    }

    add_hives(of);
    of << TEMPLATE_CC_2;
}
