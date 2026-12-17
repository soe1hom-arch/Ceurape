#include "boot_validator.hpp"
#include "avb_footer.hpp"

#include <string>
#include <vector>

namespace {

constexpr uint64_t V3_V4_HEADER_SIZE = 4096;
constexpr uint64_t V3_V4_PAGE_SIZE   = 4096;
constexpr uint64_t V4_SIG_SIZE_OFFSET = 1600;

uint64_t align_up(uint64_t value, uint64_t align) {
    if (align == 0) return value;
    uint64_t rem = value % align;
    if (rem == 0) return value;
    return value + (align - rem);
}

void check_max_size(uint64_t actual_size, uint64_t max_img_size, Report& report) {
    if (max_img_size == 0) return;
    if (actual_size > max_img_size) {
        report.add(CheckLevel::FAIL, "BOOT_SIZE_OVERFLOW",
                   "Ukuran image (" + std::to_string(actual_size) +
                   " B) melebihi batas (" + std::to_string(max_img_size) + " B)");
    } else {
        report.add(CheckLevel::PASS, "BOOT_SIZE_OK",
                   "Ukuran image (" + std::to_string(actual_size) +
                   " B) berada dalam batas (" + std::to_string(max_img_size) + " B)");
    }
}

void check_v0_v2_components(uint64_t kernel_sz, uint64_t ramdisk_sz, Report& report) {
    if (kernel_sz == 0 && ramdisk_sz == 0) {
        report.add(CheckLevel::WARN, "BOOT_EMPTY_PAYLOAD",
                   "Ukuran kernel dan ramdisk sama-sama 0 byte");
    } else if (kernel_sz == 0) {
        report.add(CheckLevel::WARN, "BOOT_ZERO_KERNEL",
                   "Ukuran kernel 0 byte");
    } else if (ramdisk_sz == 0) {
        report.add(CheckLevel::WARN, "BOOT_EMPTY_RAMDISK",
                   "Ukuran ramdisk 0 byte (tidak terdeteksi ramdisk pada header)");
    }
}

void check_v3_v4_components(uint64_t kernel_sz, uint64_t ramdisk_sz, Report& report) {
    if (kernel_sz == 0 && ramdisk_sz == 0) {
        report.add(CheckLevel::WARN, "BOOT_EMPTY_PAYLOAD",
                   "Ukuran kernel dan ramdisk sama-sama 0 byte");
    } else if (kernel_sz == 0 && ramdisk_sz > 0) {
        report.add(CheckLevel::WARN, "BOOT_NO_KERNEL",
                   "Ukuran kernel 0 byte (umum pada init_boot)");
    }
}

void validate_android_boot(BinaryReader& reader, const BootCheckOptions& opts, ReportMeta& meta, Report& report) {
    if (reader.size() < 1664) {
        report.add(CheckLevel::FAIL, "BOOT_HDR_SHORT",
                   "Ukuran file terlalu kecil untuk Android boot header");
        return;
    }

    uint32_t hdr_ver = 0;
    if (!reader.read_u32_le(40, hdr_ver)) {
        report.add(CheckLevel::FAIL, "BOOT_HDR_READ_ERR",
                   "Gagal membaca header_version boot image");
        return;
    }

    meta.detected_type = "ANDROID_BOOT_V" + std::to_string(hdr_ver);

    if (hdr_ver > 4) {
        report.add(CheckLevel::WARN, "BOOT_VER_UNKNOWN",
                   "header_version tidak umum (" + std::to_string(hdr_ver) +
                   "), cek batas secara konservatif");
    }

    uint64_t cursor = 0;

    if (hdr_ver <= 2) {
        uint32_t kernel_sz = 0, ramdisk_sz = 0, second_sz = 0, page_sz = 0;
        if (!reader.read_u32_le(8, kernel_sz) ||
            !reader.read_u32_le(16, ramdisk_sz) ||
            !reader.read_u32_le(24, second_sz) ||
            !reader.read_u32_le(36, page_sz)) {
            report.add(CheckLevel::FAIL, "BOOT_HDR_READ_ERR",
                       "Gagal membaca field boot header v0-v2");
            return;
        }

        report.add(CheckLevel::PASS, "BOOT_MAGIC",
                   "Terdeteksi Android boot/recovery (header_version=" +
                   std::to_string(hdr_ver) + ", kernel=" + std::to_string(kernel_sz) +
                   " B, ramdisk=" + std::to_string(ramdisk_sz) + " B)");

        if (page_sz == 0 || (page_sz % 512) != 0) {
            report.add(CheckLevel::FAIL, "BOOT_PAGE_SIZE",
                       "Page size tidak valid: " + std::to_string(page_sz));
            return;
        }

        check_v0_v2_components(kernel_sz, ramdisk_sz, report);

        cursor = align_up(1664, page_sz);
        cursor += align_up(kernel_sz, page_sz);
        cursor += align_up(ramdisk_sz, page_sz);
        cursor += align_up(second_sz, page_sz);

        if (hdr_ver == 2) {
            uint32_t dtb_sz = 0;
            if (reader.read_u32_le(1648, dtb_sz)) {
                cursor += align_up(dtb_sz, page_sz);
            }
        }
    } else {
        if (reader.size() < V3_V4_HEADER_SIZE) {
            report.add(CheckLevel::FAIL, "BOOT_V3_HDR_SHORT",
                       "Ukuran file kurang dari header boot v3/v4 (4096 byte)");
            return;
        }

        uint32_t v3_kernel_sz = 0, v3_ramdisk_sz = 0;
        if (!reader.read_u32_le(8, v3_kernel_sz) ||
            !reader.read_u32_le(12, v3_ramdisk_sz)) {
            report.add(CheckLevel::FAIL, "BOOT_V3_READ_ERR",
                       "Gagal membaca ukuran kernel/ramdisk v3/v4");
            return;
        }

        uint32_t sig_sz = 0;
        if (hdr_ver >= 4 && reader.has_range(V4_SIG_SIZE_OFFSET + 4, 4)) {
            uint32_t raw_sig = 0;
            if (reader.read_u32_le(V4_SIG_SIZE_OFFSET + 4, raw_sig) && raw_sig <= reader.size()) {
                sig_sz = raw_sig;
            }
        }

        report.add(CheckLevel::PASS, "BOOT_MAGIC",
                   "Terdeteksi Android boot/init_boot/recovery (header_version=" +
                   std::to_string(hdr_ver) + ", kernel=" + std::to_string(v3_kernel_sz) +
                   " B, ramdisk=" + std::to_string(v3_ramdisk_sz) +
                   " B, boot_sig=" + std::to_string(sig_sz) + " B)");

        check_v3_v4_components(v3_kernel_sz, v3_ramdisk_sz, report);

        cursor = V3_V4_HEADER_SIZE;
        cursor += align_up(v3_kernel_sz, V3_V4_PAGE_SIZE);
        cursor += align_up(v3_ramdisk_sz, V3_V4_PAGE_SIZE);
        if (sig_sz > 0) {
            cursor += align_up(sig_sz, V3_V4_PAGE_SIZE);
        }
    }

    meta.parsed_end = cursor;
    meta.logical_size = cursor;

    if (cursor > reader.size()) {
        report.add(CheckLevel::FAIL, "BOOT_TRUNCATED_PAYLOAD",
                   "Total ukuran komponen (" + std::to_string(cursor) +
                   " B) melebihi ukuran file (" + std::to_string(reader.size()) +
                   " B) - kemungkinan file terpotong atau header rusak saat repack");
    } else {
        report.add(CheckLevel::PASS, "BOOT_BOUNDS_OK",
                   "Batas komponen berada dalam ukuran file (parsed_end=" +
                   std::to_string(cursor) + ", file_size=" + std::to_string(reader.size()) + ")");
        if (reader.size() > cursor) {
            report.add(CheckLevel::PASS, "BOOT_TAIL_BYTES",
                       "Terdapat sisa " + std::to_string(reader.size() - cursor) +
                       " byte setelah batas komponen (kemungkinan signature/AVB footer atau padding)");
        }
    }

    check_max_size(reader.size(), opts.max_img_size, report);
    check_avb_footer(reader, report);
}

void validate_vendor_boot(BinaryReader& reader, const BootCheckOptions& opts, ReportMeta& meta, Report& report) {
    if (reader.size() < 2112) {
        report.add(CheckLevel::FAIL, "VNDRBOOT_HDR_SHORT",
                   "Ukuran file terlalu kecil untuk vendor_boot header");
        return;
    }

    uint32_t hdr_ver = 0, page_sz = 0, kernel_sz = 0, ramdisk_sz = 0, dtb_sz = 0;
    if (!reader.read_u32_le(8, hdr_ver) ||
        !reader.read_u32_le(12, page_sz) ||
        !reader.read_u32_le(16, kernel_sz) ||
        !reader.read_u32_le(20, ramdisk_sz) ||
        !reader.read_u32_le(2124, dtb_sz)) {
        report.add(CheckLevel::FAIL, "VNDRBOOT_HDR_READ_ERR",
                   "Gagal membaca field vendor_boot header");
        return;
    }

    meta.detected_type = "VENDOR_BOOT_V" + std::to_string(hdr_ver);

    report.add(CheckLevel::PASS, "VNDRBOOT_MAGIC",
               "Terdeteksi vendor_boot (header_version=" + std::to_string(hdr_ver) +
               ", page_size=" + std::to_string(page_sz) +
               ", ramdisk=" + std::to_string(ramdisk_sz) +
               " B, dtb=" + std::to_string(dtb_sz) + " B)");

    if (page_sz == 0 || (page_sz % 512) != 0) {
        report.add(CheckLevel::FAIL, "VNDRBOOT_PAGE_SIZE",
                   "Page size vendor_boot tidak valid: " + std::to_string(page_sz));
        return;
    }

    uint64_t hdr_pages = align_up(2128, page_sz);
    uint64_t total_expected = 0;

    if (hdr_ver >= 4) {
        uint32_t vndr_tbl_sz = 0, bootcfg_sz = 0;
        if (reader.read_u32_le(2132, vndr_tbl_sz) && reader.read_u32_le(2136, bootcfg_sz)) {
            hdr_pages = align_up(2160, page_sz);
            total_expected = hdr_pages +
                             align_up(ramdisk_sz, page_sz) +
                             align_up(dtb_sz, page_sz) +
                             align_up(vndr_tbl_sz, page_sz) +
                             align_up(bootcfg_sz, page_sz);
            meta.parsed_end = total_expected;
            meta.logical_size = total_expected;
            if (total_expected > reader.size()) {
                report.add(CheckLevel::FAIL, "VNDRBOOT_V4_TRUNCATED",
                           "Ukuran komponen vendor_boot v4 (" + std::to_string(total_expected) +
                           " B) melebihi ukuran file (" + std::to_string(reader.size()) + " B)");
            } else {
                report.add(CheckLevel::PASS, "VNDRBOOT_V4_BOUNDS_OK",
                           "Batas komponen vendor_boot v4 valid (parsed_end=" +
                           std::to_string(total_expected) + ", file_size=" +
                           std::to_string(reader.size()) + ")");
            }
            check_max_size(reader.size(), opts.max_img_size, report);
            check_avb_footer(reader, report);
            return;
        }
    }

    total_expected = hdr_pages +
                     align_up(ramdisk_sz, page_sz) +
                     align_up(dtb_sz, page_sz);
    meta.parsed_end = total_expected;
    meta.logical_size = total_expected;

    if (total_expected > reader.size()) {
        report.add(CheckLevel::FAIL, "VNDRBOOT_TRUNCATED",
                   "Ukuran komponen vendor_boot (" + std::to_string(total_expected) +
                   " B) melebihi ukuran file (" + std::to_string(reader.size()) + " B)");
    } else {
        report.add(CheckLevel::PASS, "VNDRBOOT_BOUNDS_OK",
                   "Batas komponen vendor_boot berada dalam ukuran file (parsed_end=" +
                   std::to_string(total_expected) + ", file_size=" +
                   std::to_string(reader.size()) + ")");
    }

    check_max_size(reader.size(), opts.max_img_size, report);
    check_avb_footer(reader, report);
}

} // namespace

void validate_boot_family(BinaryReader& reader, const BootCheckOptions& opts, Report& report) {
    ReportMeta meta = report.meta();
    meta.file_size = reader.is_open() ? reader.size() : 0;
    meta.max_size = opts.max_img_size;

    if (!reader.is_open()) {
        report.set_meta(meta);
        report.add(CheckLevel::FAIL, "FILE_OPEN_ERR", "File tidak dapat dibuka");
        return;
    }

    if (reader.size() < 8) {
        meta.detected_type = "TOO_SMALL";
        report.set_meta(meta);
        report.add(CheckLevel::FAIL, "BOOT_TOO_SMALL", "File terlalu kecil (< 8 byte)");
        return;
    }

    std::vector<uint8_t> magic;
    if (!reader.read_bytes(0, 8, magic)) {
        report.set_meta(meta);
        report.add(CheckLevel::FAIL, "BOOT_MAGIC_READ_ERR", "Gagal membaca 8 byte magic");
        return;
    }

    std::string mstr(reinterpret_cast<const char*>(magic.data()), magic.size());
    if (mstr == "ANDROID!") {
        validate_android_boot(reader, opts, meta, report);
        report.set_meta(meta);
        return;
    }

    if (mstr == "VNDRBOOT") {
        validate_vendor_boot(reader, opts, meta, report);
        report.set_meta(meta);
        return;
    }

    meta.detected_type = "UNKNOWN_BOOT";
    report.set_meta(meta);
    report.add(CheckLevel::FAIL, "BOOT_UNKNOWN_MAGIC",
               "Magic boot tidak dikenal ('" + mstr + "') - bukan ANDROID! atau VNDRBOOT");
    check_max_size(reader.size(), opts.max_img_size, report);
}
