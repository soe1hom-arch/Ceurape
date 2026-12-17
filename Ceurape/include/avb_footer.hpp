#pragma once

#include "reader.hpp"
#include "verdict.hpp"

#include <cstdint>

struct AvbFooterInfo {
    bool found = false;
    uint32_t major_version = 0;
    uint32_t minor_version = 0;
    uint64_t original_image_size = 0;
    uint64_t vbmeta_offset = 0;
    uint64_t vbmeta_size = 0;
};

bool parse_avb_footer(BinaryReader& reader, AvbFooterInfo& out);
void check_avb_footer(BinaryReader& reader, Report& report);
