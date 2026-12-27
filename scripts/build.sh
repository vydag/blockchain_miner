#!/usr/bin/env bash
# build.sh – Biên dịch toàn bộ chương trình và bộ kiểm thử vào thư mục build/.
# Chạy từ bất kỳ đâu:  ./scripts/build.sh
# Dừng ngay khi có lỗi biên dịch (set -e).

set -euo pipefail

# Chuyển về thư mục gốc của kho (thư mục cha của scripts/), để đường dẫn bên dưới luôn đúng.
cd "$(dirname "$0")/.."

CC=gcc
CFLAGS="-O2 -Wall -Wextra"
SRC=src/miner
LIB="-lcrypto"

mkdir -p build

echo "[build] miner_seq (tuan tu)"
$CC $CFLAGS $SRC/miner_seq.c $SRC/block.c $SRC/pow.c -o build/miner_seq $LIB

echo "[build] miner_par (song song, OpenMP)"
$CC $CFLAGS -fopenmp $SRC/miner_par.c $SRC/block.c $SRC/pow.c -o build/miner_par $LIB

echo "[build] miner_chain (dao noi tiep nhieu block)"
$CC $CFLAGS -fopenmp $SRC/miner_chain.c $SRC/block.c $SRC/pow.c -o build/miner_chain $LIB

echo "[build] test_block"
$CC $CFLAGS tests/test_block.c $SRC/block.c -o build/test_block

echo "[build] test_pow"
$CC $CFLAGS tests/test_pow.c $SRC/pow.c $SRC/block.c -o build/test_pow $LIB

echo "[build] Xong. Cac file chay nam trong build/"
