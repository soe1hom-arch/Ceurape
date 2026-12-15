#!/usr/bin/env sh
set -u

SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
REPO_ROOT="$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)"

# Pencarian otomatis lokasi binary imgcheck (prioritas: env -> home Termux -> repo root -> sub-folder imgcheck)
if [ -n "${IMGCHECK_BIN:-}" ]; then
    BIN="$IMGCHECK_BIN"
elif [ -x "$HOME/imgcheck" ]; then
    BIN="$HOME/imgcheck"
elif [ -x "$HOME/imgcheck/imgcheck" ]; then
    BIN="$HOME/imgcheck/imgcheck"
elif [ -x "$REPO_ROOT/imgcheck" ]; then
    BIN="$REPO_ROOT/imgcheck"
elif [ -x "$REPO_ROOT/imgcheck/imgcheck" ]; then
    BIN="$REPO_ROOT/imgcheck/imgcheck"
else
    BIN="$HOME/imgcheck"
fi

STRICT_MODE=0
INTERACTIVE_MODE=0
IMAGE_DIR="${IMAGE_DIR:-$HOME/storage/shared}"
CUSTOM_ITEMS=""

print_usage() {
    cat <<'EOF'
Usage:
  check_image.sh [--dir <folder_img>] [--strict | --interactive] [--bin <path_imgcheck>]
  check_image.sh --item "<mode>:<nama_file>[:<max_size_bytes>]" [...]

Contoh:
  ./scripts/check_image.sh
  ./scripts/check_image.sh --dir ~/storage/shared/extracted --strict
  ./scripts/check_image.sh --item "--fs:system.img:716845056" --item "--boot:boot.img:100663296"

Exit codes:
  0 : Semua image berstatus SAFE_CANDIDATE (tidak ada WARN maupun FAIL)
  1 : Ada image berstatus CAUTION (WARN) dan tidak ada FAIL (atau dihentikan dalam --strict)
  2 : Ada image berstatus UNSAFE (FAIL) atau error eksekusi/argumen
EOF
}

while [ "$#" -gt 0 ]; do
    case "$1" in
        --dir)
            [ "$#" -ge 2 ] || { echo "[ERROR] --dir membutuhkan path folder" >&2; exit 2; }
            IMAGE_DIR="$2"
            shift 2
            ;;
        --bin)
            [ "$#" -ge 2 ] || { echo "[ERROR] --bin membutuhkan path binary" >&2; exit 2; }
            BIN="$2"
            shift 2
            ;;
        --strict)
            STRICT_MODE=1
            INTERACTIVE_MODE=0
            shift
            ;;
        --interactive)
            INTERACTIVE_MODE=1
            STRICT_MODE=0
            shift
            ;;
        --item)
            [ "$#" -ge 2 ] || { echo "[ERROR] --item membutuhkan format mode:file[:max_size]" >&2; exit 2; }
            CUSTOM_ITEMS="${CUSTOM_ITEMS}${2}"
            CUSTOM_ITEMS="${CUSTOM_ITEMS}
"
            shift 2
            ;;
        -h|--help)
            print_usage
            exit 0
            ;;
        *)
            echo "[ERROR] Argumen tidak dikenal: $1" >&2
            print_usage >&2
            exit 2
            ;;
    esac
done

if [ ! -x "$BIN" ]; then
    echo "[ERROR] Binary imgcheck tidak ditemukan atau belum executable: $BIN" >&2
    echo "        Jalankan: chmod +x \"$BIN\" atau tentukan lewat --bin / IMGCHECK_BIN" >&2
    exit 2
fi

# Daftar partisi default (format per baris: mode:filename:max_size_bytes)
# Kosongkan max_size_bytes jika tidak ingin membatasi ukuran maksimum.
DEFAULT_ITEMS="--boot:boot.img:
--boot:init_boot.img:
--fs:system.img:
--fs:vendor.img:
--fs:product.img:
--super:super.img:"

if [ -n "$CUSTOM_ITEMS" ]; then
    ITEMS="$CUSTOM_ITEMS"
else
    ITEMS="$DEFAULT_ITEMS"
fi

count_total=0
count_safe=0
count_caution=0
count_unsafe=0
count_skipped=0

IFS='
'
for entry in $ITEMS; do
    # Lewati baris kosong
    [ -n "$entry" ] || continue

    mode="$(printf '%s' "$entry" | cut -d':' -f1)"
    fname="$(printf '%s' "$entry" | cut -d':' -f2)"
    max_sz="$(printf '%s' "$entry" | cut -d':' -f3)"

    [ -n "$mode" ] && [ -n "$fname" ] || continue

    img_path="$IMAGE_DIR/$fname"
    if [ ! -f "$img_path" ]; then
        echo "[SKIP] File tidak ada, dilewati: $img_path"
        count_skipped=$((count_skipped + 1))
        continue
    fi

    count_total=$((count_total + 1))
    echo "=========================================="
    echo "Memeriksa ($mode): $img_path"
    if [ -n "$max_sz" ]; then
        "$BIN" "$mode" "$img_path" --max-size "$max_sz"
    else
        "$BIN" "$mode" "$img_path"
    fi
    rc=$?

    case "$rc" in
        0)
            echo "[OK] SAFE_CANDIDATE -> $fname"
            count_safe=$((count_safe + 1))
            ;;
        1)
            echo "[WARN] CAUTION -> $fname" >&2
            count_caution=$((count_caution + 1))
            if [ "$STRICT_MODE" -eq 1 ]; then
                echo "[STOP] Mode --strict aktif: menghentikan karena CAUTION pada $fname" >&2
                exit 1
            fi
            if [ "$INTERACTIVE_MODE" -eq 1 ]; then
                printf "Lanjutkan proses meski ada CAUTION pada %s? [y/N]: " "$fname"
                read -r ans || ans="n"
                case "$ans" in
                    y|Y|yes|YES)
                        echo "[INFO] Melanjutkan setelah konfirmasi pada $fname"
                        ;;
                    *)
                        echo "[STOP] Dibatalkan oleh pengguna pada $fname" >&2
                        exit 1
                        ;;
                esac
            fi
            ;;
        2)
            echo "[FAIL] UNSAFE -> $fname" >&2
            count_unsafe=$((count_unsafe + 1))
            echo "[STOP] Menghentikan skrip karena verdict UNSAFE pada $fname" >&2
            exit 2
            ;;
        *)
            echo "[FAIL] Exit code tidak terduga ($rc) -> $fname" >&2
            count_unsafe=$((count_unsafe + 1))
            exit 2
            ;;
    esac
done
unset IFS

echo "=========================================="
echo "Ringkasan Validasi Image:"
echo "  Diperiksa : $count_total"
echo "  SAFE      : $count_safe"
echo "  CAUTION   : $count_caution"
echo "  UNSAFE    : $count_unsafe"
echo "  Dilewati  : $count_skipped"

if [ "$count_unsafe" -gt 0 ]; then
    exit 2
elif [ "$count_caution" -gt 0 ]; then
    exit 1
else
    exit 0
fi
