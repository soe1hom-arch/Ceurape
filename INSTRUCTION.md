## 1. Pengujian Dasar (--fs & --boot). 

`bash`

#### Cek image filesystem / sparse (EROFS, EXT4, F2FS, Sparse)
`./Ceurape --fs /sdcard/system.img`

#### Cek image boot / init_boot / vendor_boot
`./Ceurape --boot /sdcard/boot.img`
`./Ceurape --boot /sdcard/init_boot.img`

## 2.Pengujian Batas Ukuran (--max-size) & Exit Code

#### Uji batas ukuran yang lolos (exit code 0 untuk SAFE_CANDIDATE)
`./Ceurape --fs /sdcard/system.img --max-size 1073741824
echo "Exit code: $?"`

#### Uji batas ukuran yang terlampaui (exit code 2 untuk UNSAFE)
`./Ceurape --fs /sdcard/system.img --max-size 100663296
echo "Exit code: $?"`

## 3. Pengujian Output JSON (--json)

#### Output JSON terstruktur
`./Ceurape --fs /sdcard/system.img --json`
`./Ceurape --boot /sdcard/boot.img --max-size 100663296 --json`

#### Parse JSON dengan jq (jika terpasang)
`./Ceurape --fs /sdcard/system.img --json | jq '.verdict, .exit_code, .metadata'`

#### Parse JSON dengan Python (bawaan Termux / Linux)
`./Ceurape --fs /sdcard/system.img --json | python3 -c "import sys, json; d=json.load(sys.stdin); print(d['verdict'], d['exit_code'], d['metadata'])"`

## 4. Pengujian Kasus Error / File Rusak

#### File tidak ada (exit code 2)
`./Ceurape --fs /sdcard/tidak_ada.img
echo "Exit code: $?"`

#### File kosong 0 byte (exit code 2)
`: > /tmp/empty_test.img
./Ceurape --fs /tmp/empty_test.img
echo "Exit code: $?"
rm -f /tmp/empty_test.img`

#### Nilai --max-size tidak valid (exit code 2)
`./Ceurape --fs /sdcard/system.img --max-size abc
echo "Exit code: $?"`


## Kompilasi (Build)


`g++ -std=c++17 -O2 -Wall -Wextra -Iinclude \
  src/main.cpp src/reader.cpp src/verdict.cpp src/avb_footer.cpp \
  src/fs_validator.cpp src/boot_validator.cpp src/super_validator.cpp \
  -o Ceurape`

