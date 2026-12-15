#pragma once

#include "reader.hpp"
#include "verdict.hpp"

#include <cstdint>

struct BootCheckOptions {
    uint64_t max_img_size = 0; // 0 = tidak dibatasi
};

void validate_boot_family(BinaryReader& reader, const BootCheckOptions& opts, Report& report);
