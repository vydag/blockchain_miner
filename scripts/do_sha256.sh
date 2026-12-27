#!/usr/bin/env bash
# do_sha256.sh: đo ba cách gọi SHA-256 của OpenSSL với số luồng khác nhau
# kết quả thô ghi vào results/sha256/do_sha256.csv, bảng trung vị in ra màn hình
#
#   bash scripts/do_sha256.sh
#   REPS=2 N=200000 P_LIST="1 2" bash scripts/do_sha256.sh    # chạy thử nhanh

set -euo pipefail
cd "$(dirname "$0")/.."

REPS="${REPS:-5}"
N="${N:-500000}"                  # số chuỗi mỗi luồng phải băm
P_LIST="${P_LIST:-1 2 4 8 16}"
OUT="${OUT:-results/sha256/do_sha256.csv}"

mkdir -p build "$(dirname "$OUT")"
gcc -O2 -Wall -Wextra -fopenmp scripts/do_sha256.c -o build/do_sha256 -lcrypto

echo "lan,cach,so_luong,so_bam_moi_luong,thoi_gian_s,toc_do_hash_s" > "$OUT"
for lan in $(seq 1 "$REPS"); do
    echo "Lần chạy $lan/$REPS" >&2
    for p in $P_LIST; do
        for cach in 0 1 2; do
            build/do_sha256 "$lan" "$cach" "$p" "$N" >> "$OUT"
        done
    done
done

python3 - "$OUT" <<'PY'
import csv, statistics as st, sys
from collections import defaultdict
g = defaultdict(list)
for r in csv.DictReader(open(sys.argv[1])):
    g[(r["cach"], int(r["so_luong"]))].append(float(r["thoi_gian_s"]))
print("\ncách               luồng  trung vị(s)   min     max")
for (c, p), t in sorted(g.items()):
    print(f"{c:18s} {p:5d}  {st.median(t):10.3f}  {min(t):6.3f}  {max(t):6.3f}")
PY
echo "Kết quả thô: $OUT" >&2
