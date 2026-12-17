#include "boot_validator.hpp"
#include "fs_validator.hpp"
#include "reader.hpp"
#include "super_validator.hpp"
#include "verdict.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

void print_usage() {
    std::cout << "Usage:\n"
              << "  Ceurape --fs <image_file> [--max-size <bytes>] [--json]\n"
              << "  Ceurape --boot <image_file> [--max-size <bytes>] [--json]\n"
              << "  Ceurape --super <image_file> [--max-size <bytes>] [--json]\n";
}

} // namespace

int main(int argc, char* argv[]) {
    std::string mode;
    std::string target_path;
    uint64_t max_size = 0;
    bool json_output = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--fs" && i + 1 < argc) {
            mode = "fs";
            target_path = argv[++i];
        } else if (arg == "--boot" && i + 1 < argc) {
            mode = "boot";
            target_path = argv[++i];
        } else if (arg == "--super" && i + 1 < argc) {
            mode = "super";
            target_path = argv[++i];
        } else if (arg == "--max-size" && i + 1 < argc) {
            max_size = std::strtoull(argv[++i], nullptr, 10);
        } else if (arg == "--json") {
            json_output = true;
        } else if (arg == "-h" || arg == "--help") {
            print_usage();
            return 0;
        } else {
            std::cerr << "Argumen tidak dikenal: " << arg << "\n";
            print_usage();
            return 2;
        }
    }

    if (mode.empty() || target_path.empty()) {
        print_usage();
        return 2;
    }

    BinaryReader reader(target_path);
    Report report;

    if (!reader.is_open()) {
        report.add(CheckLevel::FAIL, "OPEN_FAILED", "Tidak bisa membuka file: " + target_path);
        if (json_output) {
            report.print_json(target_path, mode);
        } else {
            report.print_text(target_path);
        }
        return report.exit_code();
    }

    if (mode == "fs") {
        FsCheckOptions opts;
        opts.max_part_size = max_size;
        validate_fs_or_sparse(reader, opts, report);
    } else if (mode == "boot") {
        BootCheckOptions opts;
        opts.max_img_size = max_size;
        validate_boot_family(reader, opts, report);
    } else if (mode == "super") {
        SuperCheckOptions opts;
        opts.max_super_size = max_size;
        validate_super_image(reader, opts, report);
    }

    if (json_output) {
        report.print_json(target_path, mode);
    } else {
        report.print_text(target_path);
    }
    return report.exit_code();
}
