# kiem_dinh_phan_cung.sh: ba phép đo để xem giới hạn của đường speedup nằm ở phần cứng hay ở code
#   1. n tiến trình miner_seq độc lập chạy cùng lúc (không chung bộ nhớ, không OpenMP), cộng tốc độ
#      nếu đường này giống đường speedup của miner_par thì giới hạn là phần cứng, không phải code
#   2. ghim một tiến trình vào từng luồng logic, đo tốc độ của từng luồng
#      luồng nào nhanh hơn rõ rệt thì khác loại lõi (P-core hay E-core)
#   3. ghim hai tiến trình vào luồng 0 và luồng j, đo tổng tốc độ
#      tổng thấp hơn hẳn các cặp khác thì j và 0 dùng chung một lõi vật lý (siêu phân luồng)
# cần taskset (util-linux). Kết quả thô ghi trong results/phan_cung/
#
#   bash scripts/kiem_dinh_phan_cung.sh
#   D=5 REPS=2 N_LIST="1 2" bash scripts/kiem_dinh_phan_cung.sh    # chạy thử nhanh

set -euo pipefail
cd "$(dirname "$0")/.."

D="${D:-6}"
REPS="${REPS:-5}"
N_LIST="${N_LIST:-1 2 4 8 12 16}"
BLOCK="${BLOCK:-tests/data/block1.txt}"
SEQ=build/miner_seq
RA=results/phan_cung

[ -x "$SEQ" ] || { echo "Chưa có build/, hãy chạy: bash scripts/build.sh" >&2; exit 1; }
command -v taskset >/dev/null || { echo "Thiếu taskset, cài bằng: sudo apt install util-linux" >&2; exit 1; }
mkdir -p "$RA"
N=$(nproc)

# cột 11 của dòng CSV là tốc độ hash/s
toc_do() { awk -F, '{print $11}'; }
tong_toc_do() { cat "$@" | awk -F, '{s+=$11} END{printf "%.0f", s}'; }

echo "lan,n_tien_trinh,tong_hash_s" > "$RA/p1_doc_lap.csv"
echo "cpu,lan,hash_s" > "$RA/p2_tung_luong.csv"
echo "cpu_a,cpu_b,lan,tong_hash_s" > "$RA/p3_cap_luong.csv"

# phép đo 1: n tiến trình độc lập
echo "Phép đo 1: tiến trình độc lập" >&2
for lan in $(seq 1 "$REPS"); do
    for n in $N_LIST; do
        tmp=$(mktemp -d)
        for i in $(seq 1 "$n"); do
            "$SEQ" "$BLOCK" "$D" > "$tmp/$i.txt" 2>/dev/null &
        done
        wait
        echo "$lan,$n,$(tong_toc_do "$tmp"/*.txt)" >> "$RA/p1_doc_lap.csv"
        rm -rf "$tmp"
    done
done

# phép đo 2: từng luồng logic
echo "Phép đo 2: từng luồng logic ($N luồng)" >&2
for c in $(seq 0 $((N - 1))); do
    for lan in $(seq 1 "$REPS"); do
        v=$(taskset -c "$c" "$SEQ" "$BLOCK" "$D" 2>/dev/null | toc_do)
        echo "$c,$lan,$v" >> "$RA/p2_tung_luong.csv"
    done
done

# phép đo 3: cặp luồng (0, j)
echo "Phép đo 3: cặp luồng" >&2
for j in $(seq 1 $((N - 1))); do
    for lan in $(seq 1 "$REPS"); do
        tmp=$(mktemp -d)
        taskset -c 0 "$SEQ" "$BLOCK" "$D" > "$tmp/a.txt" 2>/dev/null &
        taskset -c "$j" "$SEQ" "$BLOCK" "$D" > "$tmp/b.txt" 2>/dev/null &
        wait
        echo "0,$j,$lan,$(tong_toc_do "$tmp/a.txt" "$tmp/b.txt")" >> "$RA/p3_cap_luong.csv"
        rm -rf "$tmp"
    done
done

# tóm tắt bằng trung vị
python3 - "$RA" <<'PY'
import csv, statistics as st, sys
from collections import defaultdict
ra = sys.argv[1]
def doc(f): return list(csv.DictReader(open(f"{ra}/{f}")))

g = defaultdict(list)
for r in doc("p1_doc_lap.csv"): g[int(r["n_tien_trinh"])].append(float(r["tong_hash_s"]))
goc = st.median(g[min(g)])
print("\nPhép đo 1: n tiến trình độc lập (so với 1 tiến trình)")
print("  n   tổng hash/s (trung vị)   gấp mấy lần   hiệu suất")
for n in sorted(g):
    m = st.median(g[n]); print(f"{n:3d}   {m:20,.0f}   {m/goc:10.2f}   {m/goc/n*100:8.0f}%")

g = defaultdict(list)
for r in doc("p2_tung_luong.csv"): g[int(r["cpu"])].append(float(r["hash_s"]))
print("\nPhép đo 2: tốc độ từng luồng logic (hash/s, trung vị)")
for c in sorted(g): print(f"  luồng {c:2d}: {st.median(g[c]):12,.0f}")

g = defaultdict(list)
for r in doc("p3_cap_luong.csv"): g[int(r["cpu_b"])].append(float(r["tong_hash_s"]))
print("\nPhép đo 3: tổng tốc độ của cặp (0, j) (hash/s, trung vị)")
for j in sorted(g): print(f"  cặp (0,{j:2d}): {st.median(g[j]):12,.0f}")
PY
