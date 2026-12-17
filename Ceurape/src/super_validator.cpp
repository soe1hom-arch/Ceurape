#include "super_validator.hpp"

#include <string>

namespace {

constexpr uint32_t LP_GEOMETRY_MAGIC = 0x67446c61; // "gDla"
constexpr uint32_t LP_METADATA_MAGIC = 0x30504c30; // "0PL0"

// Pada layout standar Android super image, geometry berada di awal (offset 4096 / 0x1000)
// dan metadata slot biasanya dimulai setelahnya (sering kali offset 12288 / 0x3000).
constexpr uint64_t DEFAULT_GEOM_OFFSET     = 0x1000;
constexpr uint64_t DEFAULT_METADATA_OFFSET = 0x3000;

void check_max_size(uint64_t actual_size, uint64_t max_super_size, Report& report) {
    if (max_super_size == 0) return;
    if (actual_size > max_super_size) {
        report.add(CheckLevel::FAIL, "SUPER_SIZE_OVERFLOW",
                   "Ukuran super image (" + std::to_string(actual_size) +
                   ") melebihi batas (" + std::to_string(max_super_size) + ")");
    } else {
        report.add(CheckLevel::PASS, "SUPER_SIZE_OK",
                   "Ukuran super image (" + std::to_string(actual_size) +
                   ") berada dalam batas (" + std::to_string(max_super_size) + ")");
    }
}

uint64_t find_geometry_offset(BinaryReader& reader) {
    uint32_t m = 0;
    if (reader.has_range(DEFAULT_GEOM_OFFSET, 4) &&
        reader.read_u32_le(DEFAULT_GEOM_OFFSET, m) &&
        m == LP_GEOMETRY_MAGIC) {
        return DEFAULT_GEOM_OFFSET;
    }

    // Scan kelipatan 4096 byte hingga 1 MB pertama jika offset berbeda
    for (uint64_t off = 0; off + 4 <= 1048576 && off + 4 <= reader.size(); off += 4096) {
        if (reader.read_u32_le(off, m) && m == LP_GEOMETRY_MAGIC) {
            return off;
        }
    }
    return 0;
}

uint64_t find_metadata_offset(BinaryReader& reader, uint64_t start_after) {
    uint32_t m = 0;
    if (reader.has_range(DEFAULT_METADATA_OFFSET, 4) &&
        reader.read_u32_le(DEFAULT_METADATA_OFFSET, m) &&
        m == LP_METADATA_MAGIC) {
        return DEFAULT_METADATA_OFFSET;
    }

    for (uint64_t off = start_after; off + 4 <= 2097152 && off + 4 <= reader.size(); off += 4096) {
        if (reader.read_u32_le(off, m) && m == LP_METADATA_MAGIC) {
            return off;
        }
    }
    return 0;
}

} // namespace

void validate_super_image(BinaryReader& reader, const SuperCheckOptions& opts, Report& report) {
    if (!reader.is_open()) {
        report.add(CheckLevel::FAIL, "FILE_OPEN_ERR", "File tidak dapat dibuka");
        return;
    }

    if (reader.size() < 16384) {
        report.add(CheckLevel::FAIL, "SUPER_TOO_SMALL",
                   "Ukuran file terlalu kecil untuk menjadi super image yang valid");
        return;
    }

    uint64_t geom_off = find_geometry_offset(reader);
    uint32_t geom_magic = 0;
    if (!reader.read_u32_le(geom_off, geom_magic) || geom_magic != LP_GEOMETRY_MAGIC) {
        report.add(CheckLevel::FAIL, "LP_GEOM_NOT_FOUND",
                   "LP geometry magic (gDla) tidak ditemukan (mungkin raw super kosong/korup atau bukan super image)");
        check_max_size(reader.size(), opts.max_super_size, report);
        return;
    }

    uint32_t struct_size = 0, meta_max_size = 0, meta_slot_cnt = 0, logical_blk_sz = 0;
    if (!reader.read_u32_le(geom_off + 4, struct_size) ||
        !reader.read_u32_le(geom_off + 12, meta_max_size) ||
        !reader.read_u32_le(geom_off + 16, meta_slot_cnt) ||
        !reader.read_u32_le(geom_off + 20, logical_blk_sz)) {
        report.add(CheckLevel::FAIL, "LP_GEOM_READ_ERR", "Gagal membaca field LP geometry");
        return;
    }

    report.add(CheckLevel::PASS, "LP_GEOM_FOUND",
               "LP geometry ditemukan di offset 0x" + std::to_string(geom_off) +
               " (slots=" + std::to_string(meta_slot_cnt) +
               ", logical_blk_sz=" + std::to_string(logical_blk_sz) + ")");

    if (logical_blk_sz == 0 || (logical_blk_sz % 512) != 0) {
        report.add(CheckLevel::FAIL, "LP_BLK_SIZE_INVALID",
                   "Logical block size tidak valid: " + std::to_string(logical_blk_sz));
        return;
    }

    if (meta_slot_cnt == 0 || meta_slot_cnt > 16) {
        report.add(CheckLevel::WARN, "LP_SLOT_COUNT_UNUSUAL",
                   "Jumlah metadata slot tidak lazim: " + std::to_string(meta_slot_cnt));
    }

    uint64_t meta_off = find_metadata_offset(reader, geom_off + 4096);
    uint32_t meta_magic = 0;
    if (!reader.read_u32_le(meta_off, meta_magic) || meta_magic != LP_METADATA_MAGIC) {
        report.add(CheckLevel::FAIL, "LP_META_NOT_FOUND",
                   "LP metadata header (0PL0) tidak ditemukan");
        check_max_size(reader.size(), opts.max_super_size, report);
        return;
    }

    uint16_t major_ver = 0, minor_ver = 0;
    uint32_t meta_hdr_size = 0, meta_total_size = 0;
    if (!reader.read_u16_le(meta_off + 4, major_ver) ||
        !reader.read_u16_le(meta_off + 6, minor_ver) ||
        !reader.read_u32_le(meta_off + 8, meta_hdr_size) ||
        !reader.read_u32_le(meta_off + 12, meta_total_size)) {
        report.add(CheckLevel::FAIL, "LP_META_READ_ERR", "Gagal membaca LP metadata header");
        return;
    }

    report.add(CheckLevel::PASS, "LP_META_FOUND",
               "LP metadata v" + std::to_string(major_ver) + "." + std::to_string(minor_ver) +
               " ditemukan di offset 0x" + std::to_string(meta_off) +
               " (hdr_size=" + std::to_string(meta_hdr_size) +
               ", total_size=" + std::to_string(meta_total_size) + ")");

    if (meta_hdr_size < 40 || meta_total_size < meta_hdr_size) {
        report.add(CheckLevel::FAIL, "LP_META_SIZE_INVALID",
                   "Ukuran LP metadata header/tabel tidak konsisten");
        return;
    }

    if (!reader.has_range(meta_off, meta_total_size)) {
        report.add(CheckLevel::FAIL, "LP_META_TRUNCATED",
                   "Tabel LP metadata melebihi ukuran file super (file terpotong/korup)");
        return;
    }

    // Baca descriptor table counts di LP metadata header standar (offset 0x20..0x64)
    uint32_t part_cnt = 0, part_entry_sz = 0;
    uint32_t ext_cnt = 0, ext_entry_sz = 0;
    uint32_t grp_cnt = 0, grp_entry_sz = 0;
    uint32_t dev_cnt = 0, dev_entry_sz = 0;

    if (meta_hdr_size >= 0x64 &&
        reader.read_u32_le(meta_off + 0x20, part_cnt) &&
        reader.read_u32_le(meta_off + 0x24, part_entry_sz) &&
        reader.read_u32_le(meta_off + 0x28, ext_cnt) &&
        reader.read_u32_le(meta_off + 0x2C, ext_entry_sz) &&
        reader.read_u32_le(meta_off + 0x30, grp_cnt) &&
        reader.read_u32_le(meta_off + 0x34, grp_entry_sz) &&
        reader.read_u32_le(meta_off + 0x38, dev_cnt) &&
        reader.read_u32_le(meta_off + 0x3C, dev_entry_sz)) {
        report.add(CheckLevel::PASS, "LP_TABLES_SUMMARY",
                   "Partitions=" + std::to_string(part_cnt) +
                   ", Extents=" + std::to_string(ext_cnt) +
                   ", Groups=" + std::to_string(grp_cnt) +
                   ", BlockDevices=" + std::to_string(dev_cnt));

        if (part_cnt == 0 || ext_cnt == 0) {
            report.add(CheckLevel::WARN, "LP_EMPTY_TABLES",
                       "Jumlah partitions atau extents bernilai 0 - pastikan super tidak kosong saat repack");
        }
    }

    check_max_size(reader.size(), opts.max_super_size, report);
}
