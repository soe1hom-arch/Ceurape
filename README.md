<div align="center">

<img src="screenshots/logo.png" width="180" alt="ceurapè logo">

# imgcheck

A C++17 integrity and structure validator for Android firmware partition images after unpacking or repacking, designed for integration with **[AFFT-Toolkit](https://github.com/soe1hom-arch/AFFT-Toolkit)** prior to flashing.

## Features

- **Bounds-Checked Binary Reader (`BinaryReader`)**: Verifies `offset + length <= file_size` on reads to detect truncated files and prevent out-of-bounds access.
- **Filesystem & Sparse Family (`--fs`)**:
  - **Android Sparse (`0xed26ff3a`)**: Validates header fields, block size, chunk headers (`RAW`, `FILL`, `DONT_CARE`, `CRC32`), and total chunk block counts against the header.
  - **EXT4 (`0xef53` at `0x438`)**: Checks block size, block counts, and image size against the declared filesystem size.
  - **EROFS (`0xe0f5e1e2` at `0x400`)**: Checks `blkszbits`, block counts, and image size against the EROFS superblock.
  - **F2FS (`0xf2f52010` at `0x400`)**: Checks `log_blocksize`, block counts, and image size against the F2FS superblock.
- **Boot Family (`--boot`)**:
  - Detects `ANDROID!` (`boot`, `init_boot`, `recovery`) and `VNDRBOOT` (`vendor_boot`) headers, validates page sizes, and checks component bounds against file size.
- **Super Family (`--super`)**:
  - Detects LP geometry (`gDla` / `0x67446c61`) and LP metadata (`0PL0` / `0x30504c30`), verifies metadata bounds, and reports counts for partitions, extents, groups, and block devices.
- **Verdicts & Exit Codes**:
  - `SAFE_CANDIDATE` -> exit code `0`
  - `CAUTION` -> exit code `1`
  - `UNSAFE` -> exit code `2`

> **Note:** `imgcheck` performs deterministic static checks on binary structures, bounds, and internal consistency. Static validation does not replace device runtime behavior, AVB/vbmeta state checks, or hardware/kernel compatibility verification.

## Project Layout

```text
.
├── .github/
│   └── workflows/
│       └── build.yml
├── imangecheck/
|   └── include/
│       └── boot_validator.hpp
│       └── fs_validator.hpp
│       └── reader.hpp
│       └── super_validator.hpp
│       └── verdict.hpp
|   └── src/
│       └── boot_validator.cpp
│       └── fs_validator.cpp
│       └── main.cpp
│       └── reader.cpp
│       └── super_validator.cpp
│       └── verdict.cpp
├── Makefile
├── scripts/
|   └── check_image.sh
|
└── README.md
```

## Local Build

#### Linux / Termux
bash
```make clean && make```

### Running the Binary

./imgcheck --fs /path/to/system.img
./imgcheck --fs /path/to/system.img --max-size 2147483648
./imgcheck --boot /path/to/boot.img
./imgcheck --super /path/to/super.img --max-size 8589934592
> On **Termux**, place the binary inside the Termux home directory (for example `~/imgcheck/`) and run `chmod +x` before executing it.

### Batch Validation via SScript
bash
```./scripts/check_image.sh --bin ./imgcheck --dir /path/to/images --strict```

## GitHub Actions Builds

`.github/workflows/build.yml` runs automatically on pushes or pull requests to `main` (as well as manual `workflow_dispatch`) and uploads two build artifacts:
- `imgcheck-linux-x86_64`
- `imgcheck-termux-aarch64`

## License

License [Apache 2.0](https://github.com/soe1hom-arch/imgcheck/blob/main/LICENSE)
