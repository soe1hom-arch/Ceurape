#include "avb_footer.hpp"

#include <string>
#include <vector>

namespace {

constexpr uint64_t AVB_FOOTER_SIZE = 64;

uint32_t read_u32_be_from_buf(const std::vector<uint8_t>& buf, size_t off) {
    return (static_cast<uint32_t>(buf[off]) << 24) |
           (static_cast<uint32_t>(buf[off + 1]) << 16) |
           (static_cast<uint32_t>(buf[off + 2]) << 8) |
           static_cast<uint32_t>(buf[off + 3]);
}

uint64_t read_u64_be_from_buf(const std::vector<uint8_t>& buf, size_t off) {
    uint64_t v = 0;
    for (size_t i = 0; i < 8; ++i) {
        v = (v << 8) | static_cast<uint64_t>(buf[off + i]);
    }
    return v;
}

} // namespace

bool parse_avb_footer(BinaryReader& reader, AvbFooterInfo& out) {
    out = AvbFooterInfo{};
    if (!reader.is_open() || reader.size() < AVB_FOOTER_SIZE) {
        return false;
    }

    uint64_t footer_offset = reader.size() - AVB_FOOTER_SIZE;
    std::vector<uint8_t> buf;
    if (!reader.read_bytes(footer_offset, static_cast<size_t>(AVB_FOOTER_SIZE), buf) ||
        buf.size() < AVB_FOOTER_SIZE) {
        return false;
    }

    if (buf[0] != 'A' || buf[1] != 'V' || buf[2] != 'B' || buf[3] != 'f') {
        return false;
    }

    out.found = true;
    out.major_version = read_u32_be_from_buf(buf, 4);
    out.minor_version = read_u32_be_from_buf(buf, 8);
    out.original_image_size = read_u64_be_from_buf(buf, 12);
    out.vbmeta_offset = read_u64_be_from_buf(buf, 20);
    out.vbmeta_size = read_u64_be_from_buf(buf, 28);
    return true;
}

void check_avb_footer(BinaryReader& reader, Report& report) {
    if (!reader.is_open()) {
        return;
    }

    if (reader.size() < AVB_FOOTER_SIZE) {
        report.add(CheckLevel::PASS, "AVB_FOOTER_ABSENT",
                   "Ukuran file kurang dari 64 byte; tidak ada struktur AVB footer");
        return;
    }

    AvbFooterInfo info;
    if (!parse_avb_footer(reader, info)) {
        report.add(CheckLevel::PASS, "AVB_FOOTER_ABSENT",
                   "Tidak terdeteksi magic AVBf pada 64 byte terakhir (unsigned / tanpa footer)");
        return;
    }

    report.add(CheckLevel::PASS, "AVB_FOOTER_PRESENT",
               "Terdeteksi AVB footer v" + std::to_string(info.major_version) + "." +
               std::to_string(info.minor_version) +
               " (original_image_size=" + std::to_string(info.original_image_size) +
               " B, vbmeta_offset=" + std::to_string(info.vbmeta_offset) +
               ", vbmeta_size=" + std::to_string(info.vbmeta_size) + " B)");

    if (info.original_image_size > 0 && info.original_image_size > reader.size()) {
        report.add(CheckLevel::WARN, "AVB_ORIG_SIZE_MISMATCH",
                   "original_image_size pada AVB footer (" + std::to_string(info.original_image_size) +
                   " B) melebihi ukuran file saat ini (" + std::to_string(reader.size()) + " B)");
    }
}
