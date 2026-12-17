#pragma once

#include "reader.hpp"
#include "verdict.hpp"

#include <cstdint>

struct SuperCheckOptions {
    uint64_t max_super_size = 0; // 0 = tidak dibatasi
};

void validate_super_image(BinaryReader& reader, const SuperCheckOptions& opts, Report& report);
