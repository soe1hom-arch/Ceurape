<img src="screenshots/logo.png" width="350" alt="Ceurapè logo">

# *Ceurapèe*

A C++17 structural and integrity validator that checks unpacked or repacked Android firmware partition images before flashing, engineered for seamless integration with [AFFT-Toolkit](https://github.com/soe1hom-arch/AFFT-Toolkit) , alongside broader workflows

## Features

- **Bounds-Checked Binary Reader (`BinaryReader`)**: Verifies `offset + length <= file_size` on reads to detect truncated files and prevent out-of-bounds access.

- **Filesystem & Sparse Family (`--fs`)**:  **Android Sparse (`0xed26ff3a`)**: Validates header fields, block size, chunk headers (`RAW`, `FILL`, `DONT_CARE`, `CRC32`), and total chunk block counts against the header.

- **EXT4 (`0xef53` at `0x438`)**: Checks block size, block counts, and image size against the declared filesystem size.

- **EROFS (`0xe0f5e1e2` at `0x400`)**: Checks `blkszbits`, block counts, and image size against the EROFS superblock.

- **F2FS (`0xf2f52010` at `0x400`)**: Checks `log_blocksize`, block counts, and image size against the F2FS superblock.

- **Boot Family (`--boot`)**: Detects `ANDROID!` (`boot`, `init_boot`, `recovery`) and `VNDRBOOT` (`vendor_boot`) headers, validates page sizes, and checks component bounds against file size.

- **Super Family (`--super`)**: Detects LP geometry (`gDla` / `0x67446c61`) and LP metadata (`0PL0` / `0x30504c30`), verifies metadata bounds, and reports counts for partitions, extents, groups, and block devices.

- **Verdicts & Exit Codes**: `SAFE_CANDIDATE` -> exit code `0`
  - `CAUTION` -> exit code `1`
  - `UNSAFE` -> exit code `2`

> **Note:** `Ceurape` performs deterministic static checks on binary structures, bounds, and internal consistency. Static validation does not replace device runtime behavior, AVB/vbmeta state checks, or hardware/kernel compatibility verification.

## Project Layout

```text
.
├── .github/
│   └── workflows/
│       └── build.yml
├── Ceurape/
│   └── include/
│       └── boot_validator.hpp
│       └── fs_validator.hpp
│       └── reader.hpp
│       └── super_validator.hpp
│       └── verdict.hpp
│   └── src/
│       └── boot_validator.cpp
│       └── fs_validator.cpp
│       └── main.cpp
│       └── reader.cpp
│       └── super_validator.cpp
│       └── verdict.cpp
│   └── Makefile
├── scripts/
│   └── check_image.sh
│
└── README.md
```


## Build

Compile dari direktori root proyek menggunakan compiler C++17:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude \
  src/main.cpp src/reader.cpp src/verdict.cpp src/avb_footer.cpp \
  src/fs_validator.cpp src/boot_validator.cpp src/super_validator.cpp \
  -o Ceurape

```


## Local Build

#### Linux / Termux. 

bash
`make clean && make`

### Running the Binary
`./Ceurape --fs /path/to/system.img`
`./Ceurape --fs /path/to/system.img --max-size 2147483648`
`./Ceurape --boot /path/to/boot.img`
`./Ceurape --super /path/to/super.img --max-size 8589934592`
> On Termux, place the binary inside the Termux home directory (for example ~/Ceurape/) and run chmod +x before executing it. 

### Batch Validation via Script
bash
`./scripts/check_image.sh --bin ./Ceurape --dir /path/to/images --strict`
## GitHub Actions Builds
.github/workflows/build.yml runs automatically on pushes or pull requests to main (as well as manual workflow_dispatch) and uploads two build artifacts:
 * Ceurape-linux-x86_64
 * Ceurape-termux-aarch64

## License

License [Apache 2.0](https://github.com/soe1hom-arch/Ceurape/blob/main/LICENSE) 
