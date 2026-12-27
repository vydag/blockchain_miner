#!/usr/bin/env bash
# Đo khi giới hạn số bộ xử lý logic mà chương trình được dùng (bằng taskset).
# Chạy từ thư mục gốc dự án, sau scripts/build.sh:   bash scripts/do_so_loi.sh
# Lưu ý: trong WSL2 đây là bộ xử lý ảo, không chắc ứng với lõi vật lý cố định.
set -euo pipefail
cd "$(dirname "$0")/.."
D=${D:-7}
for N in ${NS:-4 8 12 16}; do
    if (( N > $(nproc) )); then echo "bo qua N=$N: may chi co $(nproc) bo xu ly" >&2; continue; fi
    OUT=results/raw/so_loi_N$N.csv MOI_TRUONG=results/raw/moi_truong_so_loi.txt \
    REPS=${REPS:-5} D_LIST=$D THREADS_LIST="$N" K_LIST=" " C_LIST=" " \
    taskset -c 0-$((N-1)) bash scripts/run_experiments.sh
done
