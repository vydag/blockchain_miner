# chay_D8.sh: chạy riêng D=8 vì một lần tuần tự mất khoảng 10 phút
# nhóm A là tuần tự, nhóm B là xenke và lo ở các số luồng trong THREADS
# dòng kết quả cùng định dạng với run_experiments.sh nên nối được vào thuc_nghiem.csv
#
#   bash scripts/chay_D8.sh
#   D=4 REPS=2 SEQ_REPS=2 THREADS="2" OUT=/tmp/thu.csv bash scripts/chay_D8.sh   # chạy thử nhanh

set -euo pipefail
cd "$(dirname "$0")/.."

D="${D:-8}"
REPS="${REPS:-10}"             # số lần chạy song song
SEQ_REPS="${SEQ_REPS:-5}"     # số lần chạy tuần tự
THREADS="${THREADS:-8 12 16}"      # số luồng
BLOCK="${BLOCK:-tests/data/block1.txt}"
OUT="${OUT:-results/raw/thuc_nghiem_D8.csv}"

SEQ=build/miner_seq
PAR=build/miner_par
[ -x "$SEQ" ] && [ -x "$PAR" ] || { echo "Chưa có build/, hãy chạy: bash scripts/build.sh" >&2; exit 1; }
mkdir -p "$(dirname "$OUT")"

# ghi một dòng: nhóm, lần chạy, rồi dòng CSV chương trình in ra
ghi() {
    local nhom="$1" lan="$2"
    shift 2
    echo "$nhom,$lan,$("$@" 2>/dev/null)" >> "$OUT"
}

echo "nhom,lan_chay,$($SEQ --header)" > "$OUT"

# mỗi lần chạy đi qua mọi cấu hình rồi mới sang lần sau, để nhiễu nền không dồn vào một cấu hình
for lan in $(seq 1 "$REPS"); do
    echo "Lần chạy $lan/$REPS" >&2
    if [ "$lan" -le "$SEQ_REPS" ]; then
        ghi A "$lan" "$SEQ" "$BLOCK" "$D"
    fi
    for cach in xenke lo; do
        for p in $THREADS; do
            ghi B "$lan" "$PAR" "$BLOCK" "$D" "$p" "$cach"
        done
    done
done

echo "Xong. Kết quả ở $OUT ($(($(wc -l < "$OUT") - 1)) dòng)" >&2
