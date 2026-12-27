#!/usr/bin/env bash
# kiem_race.sh: build bản song song kèm công cụ kiểm lỗi rồi chạy kiem_song_song.sh trên từng bản
#   1. AddressSanitizer + UndefinedBehaviorSanitizer (GCC): lỗi bộ nhớ, hành vi không xác định
#   2. ThreadSanitizer + Archer (Clang): data race
# Cần: gcc, clang, libomp-dev, libclang-rt-<phiên bản>-dev, libssl-dev
# Cách dùng (ở thư mục gốc dự án):  bash tests/kiem_race.sh 2>&1 | tee results/kiem_thu_log.txt
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
SRC="src/miner/miner_par.c src/miner/block.c src/miner/pow.c"
ARCHER="${ARCHER:-$(find /usr/lib -name libarcher.so 2>/dev/null | head -n 1)}"
[ -n "$ARCHER" ] || { echo "Khong tim thay libarcher.so (cai libomp-dev)" >&2; exit 1; }

echo "ngay: $(date '+%Y-%m-%d %H:%M:%S %z')"
echo "may: $(uname -sr), $(nproc) bo xu ly logic"
gcc --version | head -n 1
clang --version | head -n 1
openssl version

echo "== ASan + UBSan =="
gcc -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fopenmp $SRC -o build/par_asan -lcrypto
PAR=build/par_asan bash tests/kiem_song_song.sh

echo "== ThreadSanitizer + Archer =="
clang -O1 -g -fsanitize=thread -fopenmp $SRC -o build/par_tsan -lcrypto
OMP_TOOL_LIBRARIES="$ARCHER" ARCHER_OPTIONS="verbose=1" \
    TSAN_OPTIONS="ignore_noninstrumented_modules=1 exitcode=66" \
    build/par_tsan tests/data/block1.txt 4 4 lo 2>&1 | grep -i "archer" || {
        echo "Archer khong duoc nap, ket qua ThreadSanitizer khong dung duoc" >&2; exit 1; }
OMP_TOOL_LIBRARIES="$ARCHER" TSAN_OPTIONS="ignore_noninstrumented_modules=1 exitcode=66" \
    PAR=build/par_tsan bash tests/kiem_song_song.sh
