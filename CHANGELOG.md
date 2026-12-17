# Changelog

All notable changes to **Ceurapè** are documented in this file.

## [Unreleased]

### Added
- Added AVB Footer (`AVBf`) parser and checker (`include/avb_footer.hpp`, `src/avb_footer.cpp`) to inspect the last 64 bytes of raw filesystem images (`EXT4`, `EROFS`, `F2FS`) and boot images (`ANDROID!`, `VNDRBOOT`), reporting `AVB_FOOTER_PRESENT` (with AVB version, `original_image_size`, `vbmeta_offset`, and `vbmeta_size`), `AVB_FOOTER_ABSENT`, and `AVB_ORIG_SIZE_MISMATCH` warnings when applicable.
- Added structured `metadata` block to `--json` output (`detected_type`, `file_size`, `max_size`, `logical_size`, and `parsed_end`) via `ReportMeta` in `include/verdict.hpp` and `src/verdict.cpp`.

### Changed
- Tightened CLI `--max-size` argument parsing in `src/main.cpp` using strict `uint64_t` validation (`parse_u64_strict`) to reject non-numeric, empty, or overflowing inputs.
- Refined Android boot header v3/v4 component bounds, 4096-byte page alignment handling, and component checks in `src/boot_validator.cpp` (including clearer handling for zero-kernel `init_boot` images).
- Updated `Makefile` to compile and link `src/avb_footer.o` alongside existing validator object files and support custom `CXX` and `TARGET` variables.

## - Structured Reporting & CLI Hardening

### Added
- Added `--json` output mode (`Report::print_json`) with JSON string escaping, `verdict`, `exit_code`, and `checks` list.
- Added standardized verdict levels and exit codes (`SAFE_CANDIDATE` = `0`, `CAUTION` = `1`, `UNSAFE` = `2`).
- Added `--max-size <bytes>` partition/image size limit checks across filesystem and boot validators.

### Changed
- Improved `src/boot_validator.cpp` to handle modern boot header alignments (`v3`/`v4`) and `vendor_boot` component boundaries more accurately.
- Strengthened CLI flag parsing and error handling in `src/main.cpp`.

## - Initial Foundation

### Added
- Implemented bounds-checked `BinaryReader` (`include/reader.hpp`, `src/reader.cpp`) for safe binary traversal and range checking without out-of-bounds reads.
- Implemented `Report` system (`include/verdict.hpp`, `src/verdict.cpp`) for structured check logging (`PASS`, `WARN`, `FAIL`) and text output.
- Implemented initial filesystem and sparse validator (`include/fs_validator.hpp`, `src/fs_validator.cpp`) supporting Android Sparse (`v0.x`), `EXT4`, `EROFS`, and `F2FS`.
- Implemented initial Android Boot / `vendor_boot` validator (`include/boot_validator.hpp`, `src/boot_validator.cpp`) supporting boot headers (`v0`–`v4`) and `vendor_boot`.
- Added initial `super_validator` skeleton (`include/super_validator.hpp`, `src/super_validator.cpp`) and project `Makefile`.
