#pragma once

#include "reader.hpp"
#include "verdict.hpp"

#include <cstdint>

struct FsCheckOptions {
    uint64_t max_part_size = 0; // 0 = tidak dibatasi
};

void validate_fs_or_sparse(BinaryReader& reader, const FsCheckOptions& opts, Report& report);
