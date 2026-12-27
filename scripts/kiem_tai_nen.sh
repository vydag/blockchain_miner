# kiem_tai_nen.sh: cho vài tiến trình chạy nền chiếm lõi rồi so xenke với lo
# L là số tiến trình chạy nền, mỗi mức L chạy REPS lần cho cả hai cách chia
#
#   bash scripts/kiem_tai_nen.sh
#   D=5 REPS=2 L_LIST="0 1" P=2 bash scripts/kiem_tai_nen.sh    # chạy thử nhanh

set -euo pipefail
cd "$(dirname "$0")/.."

D="${D:-7}"
P="${P:-8}"
REPS="${REPS:-10}"
L_LIST="${L_LIST:-0 8 16}"
BLOCK="${BLOCK:-tests/data/block1.txt}"
OUT="${OUT:-results/tai_nen/tai_nen.csv}"

SEQ=build/miner_seq
PAR=build/miner_par
[ -x "$SEQ" ] && [ -x "$PAR" ] || { echo "Chưa có build/, hãy chạy: bash scripts/build.sh" >&2; exit 1; }
mkdir -p "$(dirname "$OUT")"

nen=()
tat_nen() {
    if [ ${#nen[@]} -gt 0 ]; then
        kill "${nen[@]}" 2>/dev/null || true
        wait "${nen[@]}" 2>/dev/null || true
    fi
    nen=()
}
trap tat_nen EXIT      # dừng giữa chừng cũng tắt hết tiến trình nền
trap 'exit 130' INT TERM

echo "so_tai,lan_chay,$($SEQ --header)" > "$OUT"

for L in $L_LIST; do
    echo "Tải nền: $L tiến trình" >&2
    for _ in $(seq 1 "$L"); do
        "$SEQ" "$BLOCK" 12 >/dev/null 2>&1 &    # D=12 nên không kịp xong
        nen+=($!)
    done
    sleep 3
    for lan in $(seq 1 "$REPS"); do
        for cach in xenke lo; do
            echo "$L,$lan,$("$PAR" "$BLOCK" "$D" "$P" "$cach" 2>/dev/null)" >> "$OUT"
        done
    done
    tat_nen
done

python3 - "$OUT" <<'PY'
import csv, statistics as st, sys
from collections import defaultdict
g = defaultdict(list)
for r in csv.DictReader(open(sys.argv[1])):
    g[(int(r["so_tai"]), r["che_do"])].append(float(r["t_tinh_s"]))
print("\ntải  cách    trung vị(s)  min     max     độ lệch/trung vị")
for (L, c), t in sorted(g.items()):
    m = st.median(t)
    lech = st.stdev(t) / m * 100 if len(t) > 1 else 0
    print(f"{L:3d}  {c:6s}  {m:10.3f}  {min(t):6.3f}  {max(t):6.3f}  {lech:6.1f}%")
PY
