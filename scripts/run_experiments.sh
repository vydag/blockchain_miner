# run_experiments.sh: chạy toàn bộ thực nghiệm và ghi kết quả ra CSV.
# Muốn đổi tham số thì đặt biến môi trường, ví dụ chạy thử nhanh:
#   REPS=2 D_LIST="4 5" THREADS_LIST="1 2" D_SWEEP=5 P_SWEEP=2 bash scripts/run_experiments.sh
#
# Muốn ghi ra file khác (để khỏi đè kết quả cũ) thì đặt OUT, ví dụ quét thêm K và C ở D=6, 16 luồng:
#   OUT=results/raw/quet_K_C.csv D_LIST="6" THREADS_LIST="1" D_SWEEP=6 P_SWEEP=16 \
#   C_LIST="1 10 100 1000 10000 100000 1000000" K_LIST="1 10 100 1000 10000 100000" \
#   bash scripts/run_experiments.sh
# (D_LIST và THREADS_LIST ở trên chỉ để có dòng tuần tự D=6 làm mốc cho tong_hop.py)
#
# Kết quả:
#   results/raw/thuc_nghiem.csv  mỗi dòng là một lần chạy (hai cột đầu là nhóm và lần chạy)
#   results/raw/moi_truong.txt   thông tin máy, trình biên dịch, thư viện

set -euo pipefail
cd "$(dirname "$0")/.."

# tham số, có thể ghi đè bằng biến môi trường
REPS="${REPS:-5}"                                   # số lần chạy lặp lại cho mỗi cấu hình
BLOCK="${BLOCK:-tests/data/block1.txt}"
D_LIST="${D_LIST:-5 6 7}"                           # độ khó cho nhóm A và B
THREADS_LIST="${THREADS_LIST:-1 2 4 8 12 16}"       # số luồng cho nhóm B
D_SWEEP="${D_SWEEP:-7}"                             # độ khó cho nhóm C
P_SWEEP="${P_SWEEP:-8}"                             # số luồng cho nhóm C
C_LIST="${C_LIST:-100 1000 10000 100000 1000000}"   # cỡ lô của cách chia theo lô
K_LIST="${K_LIST:-10 100 1000 10000 100000}"        # chu kỳ đọc cờ của cách xen kẽ

SEQ=build/miner_seq
PAR=build/miner_par
OUT="${OUT:-results/raw/thuc_nghiem.csv}"
MOI_TRUONG="${MOI_TRUONG:-results/raw/moi_truong.txt}"

[ -x "$SEQ" ] && [ -x "$PAR" ] || { echo "Chưa có build/, hãy chạy: bash scripts/build.sh" >&2; exit 1; }
mkdir -p "$(dirname "$OUT")" "$(dirname "$MOI_TRUONG")"

# ghi lại thông tin môi trường
{
    echo "ngay_gio: $(date '+%Y-%m-%d %H:%M:%S %z')"
    echo "commit: $(git rev-parse --short HEAD 2>/dev/null || echo khong_co_git)"
    echo "he_dieu_hanh: $(uname -a)"
    echo "gcc: $(gcc --version | head -n 1)"
    echo "openssl: $(openssl version)"
    echo "so_luong_logic (nproc): $(nproc)"
    echo "lscpu:"
    lscpu
    echo "bo_nho (free -h):"
    free -h
} > "$MOI_TRUONG"

# dòng tiêu đề của CSV
echo "nhom,lan_chay,$($SEQ --header)" > "$OUT"

# chạy một lệnh rồi ghi dòng CSV của nó vào file kết quả, kèm nhóm và lần chạy
# cách dùng: ghi <nhom> <lan_chay> <lenh...>
ghi() {
    local nhom="$1" lan="$2"
    shift 2
    local dong
    dong="$("$@" 2>/dev/null)"
    echo "$nhom,$lan,$dong" >> "$OUT"
}

# chạy khởi động một lần và bỏ kết quả, để CPU và cache vào trạng thái ổn định
echo "Đang khởi động..." >&2
"$SEQ" "$BLOCK" 5 >/dev/null 2>&1

# vòng ngoài là số lần chạy: mỗi lần đi qua mọi cấu hình rồi mới sang lần sau
# để máy nóng dần hoặc nhiễu nền không dồn vào một cấu hình
for lan in $(seq 1 "$REPS"); do
    echo "Lần chạy $lan/$REPS" >&2

    # nhóm A: tuần tự, làm mốc so sánh
    for D in $D_LIST; do
        ghi A "$lan" "$SEQ" "$BLOCK" "$D"
    done

    # nhóm B: đổi số luồng, hai cách chia, K và C để mặc định
    for D in $D_LIST; do
        for cach in xenke lo; do
            for p in $THREADS_LIST; do
                ghi B "$lan" "$PAR" "$BLOCK" "$D" "$p" "$cach"
            done
        done
    done

    # nhóm C: đổi K (xenke) và C (lo), giữ nguyên D và số luồng
    for K in $K_LIST; do
        ghi C "$lan" "$PAR" "$BLOCK" "$D_SWEEP" "$P_SWEEP" xenke "$K"
    done
    for C in $C_LIST; do
        ghi C "$lan" "$PAR" "$BLOCK" "$D_SWEEP" "$P_SWEEP" lo "$C"
    done
done

echo "Xong. Kết quả ở $OUT ($(($(wc -l < "$OUT") - 1)) dòng)" >&2