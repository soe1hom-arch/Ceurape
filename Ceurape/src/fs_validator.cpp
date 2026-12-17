#include "fs_validator.hpp"

#include <string>
#include <vector>

namespace {

constexpr uint32_t SPARSE_MAGIC = 0xed26ff3a;
constexpr uint16_t SPARSE_CHUNK_RAW       = 0xCAC1;
constexpr uint16_t SPARSE_CHUNK_FILL      = 0xCAC2;
constexpr uint16_t SPARSE_CHUNK_DONT_CARE = 0xCAC3;
constexpr uint16_t SPARSE_CHUNK_CRC32     = 0xCAC4;

constexpr uint16_t EXT4_SUPER_MAGIC = 0xEF53;
constexpr uint64_t EXT4_SB_OFFSET   = 0x400;

constexpr uint32_t EROFS_SUPER_MAGIC = 0xE0F5E1E2;
constexpr uint64_t EROFS_SB_OFFSET   = 0x400;

constexpr uint32_t F2FS_SUPER_MAGIC = 0xF2F52010; //
constexpr uint64_t F2FS_SB_OFFSET   = 0x400;      //

void check_max_size(uint64_t actual_size, uint64_t max_part_size, Report& report) {
    if (max_part_size == 0) return;
    if (actual_size > max_part_size) {
        report.add(CheckLevel::FAIL, "PART_SIZE_OVERFLOW",
                   "Ukuran (" + std::to_string(actual_size) +
                   ") melebihi batas partisi (" + std::to_string(max_part_size) + ")");
    } else {
        report.add(CheckLevel::PASS, "PART_SIZE_OK",
                   "Ukuran (" + std::to_string(actual_size) +
                   ") berada dalam batas (" + std::to_string(max_part_size) + ")");
    }
}

void validate_sparse(BinaryReader& reader, const FsCheckOptions& opts, Report& report) {
    if (reader.size() < 28) {
        report.add(CheckLevel::FAIL, "SPARSE_TRUNCATED_HDR", "Ukuran file lebih kecil dari sparse header (28 byte)");
        return;
    }

    uint16_t major = 0, minor = 0, file_hdr_sz = 0, chunk_hdr_sz = 0;
    uint32_t blk_sz = 0, total_blks = 0, total_chunks = 0;

    if (!reader.read_u16_le(4, major) ||
        !reader.read_u16_le(6, minor) ||
        !reader.read_u16_le(8, file_hdr_sz) ||
        !reader.read_u16_le(10, chunk_hdr_sz) ||
        !reader.read_u32_le(12, blk_sz) ||
        !reader.read_u32_le(16, total_blks) ||
        !reader.read_u32_le(20, total_chunks)) {
        report.add(CheckLevel::FAIL, "SPARSE_HDR_READ_ERR", "Gagal membaca field sparse header");
        return;
    }

    report.add(CheckLevel::PASS, "SPARSE_MAGIC",
               "Terdeteksi Android Sparse v" + std::to_string(major) + "." + std::to_string(minor));

    if (blk_sz == 0 || (blk_sz % 4096) != 0) {
        report.add(CheckLevel::WARN, "SPARSE_BLK_SIZE",
                   "Block size sparse tidak umum/tidak kelipatan 4096: " + std::to_string(blk_sz));
    } else {
        report.add(CheckLevel::PASS, "SPARSE_BLK_SIZE",
                   "Block size sparse: " + std::to_string(blk_sz));
    }

    if (file_hdr_sz < 28 || chunk_hdr_sz < 12) {
        report.add(CheckLevel::FAIL, "SPARSE_HDR_SIZE", "Ukuran header sparse/chunk tidak valid");
        return;
    }

    uint64_t raw_unsparsed_size = static_cast<uint64_t>(total_blks) * static_cast<uint64_t>(blk_sz);
    check_max_size(raw_unsparsed_size, opts.max_part_size, report);

    uint64_t cursor = file_hdr_sz;
    uint64_t seen_blks = 0;

    for (uint32_t i = 0; i < total_chunks; ++i) {
        if (!reader.has_range(cursor, chunk_hdr_sz)) {
            report.add(CheckLevel::FAIL, "SPARSE_CHUNK_TRUNC",
                       "Chunk ke-" + std::to_string(i) + " terpotong sebelum header selesai");
            return;
        }

        uint16_t ctype = 0;
        uint32_t csz = 0, total_sz = 0;
        if (!reader.read_u16_le(cursor, ctype) ||
            !reader.read_u32_le(cursor + 4, csz) ||
            !reader.read_u32_le(cursor + 8, total_sz)) {
            report.add(CheckLevel::FAIL, "SPARSE_CHUNK_READ_ERR",
                       "Gagal membaca chunk ke-" + std::to_string(i));
            return;
        }

        if (total_sz < chunk_hdr_sz || !reader.has_range(cursor, total_sz)) {
            report.add(CheckLevel::FAIL, "SPARSE_DATA_TRUNC",
                       "Payload chunk ke-" + std::to_string(i) + " melebihi ukuran file (file korup/terpotong)");
            return;
        }

        uint64_t payload_sz = static_cast<uint64_t>(total_sz) - chunk_hdr_sz;
        switch (ctype) {
            case SPARSE_CHUNK_RAW:
                if (payload_sz != static_cast<uint64_t>(csz) * blk_sz) {
                    report.add(CheckLevel::FAIL, "SPARSE_RAW_MISMATCH",
                               "Ukuran RAW payload tidak sesuai jumlah blok pada chunk ke-" + std::to_string(i));
                    return;
                }
                seen_blks += csz;
                break;
            case SPARSE_CHUNK_FILL:
                if (payload_sz != 4) {
                    report.add(CheckLevel::FAIL, "SPARSE_FILL_MISMATCH",
                               "Ukuran FILL payload bukan 4 byte pada chunk ke-" + std::to_string(i));
                    return;
                }
                seen_blks += csz;
                break;
            case SPARSE_CHUNK_DONT_CARE:
                seen_blks += csz;
                break;
            case SPARSE_CHUNK_CRC32:
                if (payload_sz != 4) {
                    report.add(CheckLevel::WARN, "SPARSE_CRC_SIZE",
                               "Ukuran CRC32 chunk tidak 4 byte pada chunk ke-" + std::to_string(i));
                }
                seen_blks += csz;
                break;
            default:
                report.add(CheckLevel::FAIL, "SPARSE_UNKNOWN_CHUNK",
                           "Tipe chunk sparse tidak dikenal (0x" + std::to_string(ctype) + ")");
                return;
        }

        cursor += total_sz;
    }

    if (seen_blks != total_blks) {
        report.add(CheckLevel::FAIL, "SPARSE_BLK_MISMATCH",
                   "Total blok chunk (" + std::to_string(seen_blks) +
                   ") tidak sama dengan header (" + std::to_string(total_blks) + ")");
        return;
    }

    report.add(CheckLevel::PASS, "SPARSE_CHUNKS_OK",
               "Seluruh " + std::to_string(total_chunks) + " chunk valid (" +
               std::to_string(seen_blks) + " blok)");
}

void validate_ext4(BinaryReader& reader, const FsCheckOptions& opts, Report& report) {
    uint32_t log_block_size = 0;
    uint32_t blocks_count_lo = 0;
    uint32_t blocks_count_hi = 0;
    uint32_t feature_incompat = 0;

    if (!reader.read_u32_le(EXT4_SB_OFFSET + 0x18, log_block_size) ||
        !reader.read_u32_le(EXT4_SB_OFFSET + 0x04, blocks_count_lo) ||
        !reader.read_u32_le(EXT4_SB_OFFSET + 0x150, blocks_count_hi) ||
        !reader.read_u32_le(EXT4_SB_OFFSET + 0x60, feature_incompat)) {
        report.add(CheckLevel::FAIL, "EXT4_SB_READ_ERR", "Gagal membaca superblock EXT4");
        return;
    }

    uint64_t block_size = 1024ULL << log_block_size;
    uint64_t total_blocks = (static_cast<uint64_t>(blocks_count_hi) << 32) | blocks_count_lo;
    uint64_t expected_min_size = block_size * total_blocks;

    report.add(CheckLevel::PASS, "EXT4_MAGIC",
               "Terdeteksi EXT4 (block_size=" + std::to_string(block_size) +
               ", blocks=" + std::to_string(total_blocks) + ")");

    if (expected_min_size > 0 && reader.size() < expected_min_size) {
        report.add(CheckLevel::FAIL, "EXT4_TRUNCATED",
                   "Ukuran image (" + std::to_string(reader.size()) +
                   ") lebih kecil dari ukuran filesystem EXT4 (" + std::to_string(expected_min_size) + ")");
    } else {
        report.add(CheckLevel::PASS, "EXT4_SIZE_OK", "Ukuran image mencukupi struktur EXT4");
    }

    check_max_size(reader.size(), opts.max_part_size, report);
}

void validate_erofs(BinaryReader& reader, const FsCheckOptions& opts, Report& report) {
    uint8_t blkszbits = 0;
    uint16_t root_nid = 0;
    uint32_t blocks = 0;
    std::vector<uint8_t> bbuf;

    if (!reader.read_bytes(EROFS_SB_OFFSET + 0x0C, 1, bbuf) ||
        bbuf.empty() ||
        !reader.read_u16_le(EROFS_SB_OFFSET + 0x0E, root_nid) ||
        !reader.read_u32_le(EROFS_SB_OFFSET + 0x24, blocks)) {
        report.add(CheckLevel::FAIL, "EROFS_SB_READ_ERR", "Gagal membaca superblock EROFS");
        return;
    }

    blkszbits = bbuf[0];
    if (blkszbits < 9 || blkszbits > 16) {
        report.add(CheckLevel::FAIL, "EROFS_BLKSZ_INVALID",
                   "Nilai blkszbits EROFS tidak wajar: " + std::to_string(blkszbits));
        return;
    }

    uint64_t block_size = 1ULL << blkszbits;
    uint64_t expected_min_size = block_size * static_cast<uint64_t>(blocks);

    report.add(CheckLevel::PASS, "EROFS_MAGIC",
               "Terdeteksi EROFS (block_size=" + std::to_string(block_size) +
               ", blocks=" + std::to_string(blocks) +
               ", root_nid=" + std::to_string(root_nid) + ")");

    if (expected_min_size > 0 && reader.size() < expected_min_size) {
        report.add(CheckLevel::FAIL, "EROFS_TRUNCATED",
                   "Ukuran image (" + std::to_string(reader.size()) +
                   ") lebih kecil dari ukuran filesystem EROFS (" + std::to_string(expected_min_size) + ")");
    } else {
        report.add(CheckLevel::PASS, "EROFS_SIZE_OK", "Ukuran image mencukupi struktur EROFS");
    }

    check_max_size(reader.size(), opts.max_part_size, report);
}

void validate_f2fs(BinaryReader& reader, const FsCheckOptions& opts, Report& report) {
    uint32_t log_blocksize = 0;
    uint32_t block_count_lo = 0;
    uint32_t block_count_hi = 0;

    if (!reader.read_u32_le(F2FS_SB_OFFSET + 0x10, log_blocksize) ||
        !reader.read_u32_le(F2FS_SB_OFFSET + 0x24, block_count_lo) ||
        !reader.read_u32_le(F2FS_SB_OFFSET + 0x28, block_count_hi)) { //
        report.add(CheckLevel::FAIL, "F2FS_SB_READ_ERR", "Gagal membaca superblock F2FS");
        return;
    }

    if (log_blocksize < 9 || log_blocksize > 16) {
        report.add(CheckLevel::FAIL, "F2FS_BLKSZ_INVALID",
                   "Nilai log_blocksize F2FS tidak wajar: " + std::to_string(log_blocksize));
        return;
    }

    uint64_t block_size = 1ULL << log_blocksize;
    uint64_t total_blocks = (static_cast<uint64_t>(block_count_hi) << 32) | block_count_lo;
    uint64_t expected_min_size = block_size * total_blocks;

    report.add(CheckLevel::PASS, "F2FS_MAGIC",
               "Terdeteksi F2FS (block_size=" + std::to_string(block_size) +
               ", blocks=" + std::to_string(total_blocks) + ")");

    if (expected_min_size > 0 && reader.size() < expected_min_size) {
        report.add(CheckLevel::FAIL, "F2FS_TRUNCATED",
                   "Ukuran image (" + std::to_string(reader.size()) +
                   ") lebih kecil dari ukuran filesystem F2FS (" + std::to_string(expected_min_size) + ")");
    } else {
        report.add(CheckLevel::PASS, "F2FS_SIZE_OK", "Ukuran image mencukupi struktur F2FS");
    }

    check_max_size(reader.size(), opts.max_part_size, report);
}

} // namespace

void validate_fs_or_sparse(BinaryReader& reader, const FsCheckOptions& opts, Report& report) {
    if (!reader.is_open()) {
        report.add(CheckLevel::FAIL, "FILE_OPEN_ERR", "File tidak dapat dibuka");
        return;
    }

    if (reader.size() == 0) {
        report.add(CheckLevel::FAIL, "EMPTY_FILE", "File kosong (0 byte)");
        return;
    }

    uint32_t magic32 = 0;
    if (reader.read_u32_le(0, magic32) && magic32 == SPARSE_MAGIC) {
        validate_sparse(reader, opts, report);
        return;
    }

    uint16_t ext4_magic = 0;
    if (reader.has_range(EXT4_SB_OFFSET + 0x38, 2) &&
        reader.read_u16_le(EXT4_SB_OFFSET + 0x38, ext4_magic) &&
        ext4_magic == EXT4_SUPER_MAGIC) {
        validate_ext4(reader, opts, report);
        return;
    }

    uint32_t erofs_magic = 0;
    if (reader.has_range(EROFS_SB_OFFSET, 4) &&
        reader.read_u32_le(EROFS_SB_OFFSET, erofs_magic) &&
        erofs_magic == EROFS_SUPER_MAGIC) {
        validate_erofs(reader, opts, report);
        return;
    }

    uint32_t f2fs_magic = 0;
    if (reader.has_range(F2FS_SB_OFFSET, 4) &&
        reader.read_u32_le(F2FS_SB_OFFSET, f2fs_magic) &&
        f2fs_magic == F2FS_SUPER_MAGIC) {
        validate_f2fs(reader, opts, report);
        return;
    }

    report.add(CheckLevel::WARN, "UNKNOWN_FS_MAGIC",
               "Magic sparse/EXT4/EROFS/F2FS tidak dikenali pada offset standar");
    check_max_size(reader.size(), opts.max_part_size, report);
}
