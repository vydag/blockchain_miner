#!/usr/bin/env bash
# kiem_song_song.sh: chạy miner_par với nhiều số luồng và tham số K, C rồi kiểm lại kết quả
#   mỗi lần chạy, chương trình tự xác minh (thoát khác 0 nếu sai); script còn băm lại Nonce in ra
#   bằng sha256sum và kiểm tra đủ D chữ số 0.
# Cách dùng (chạy sau bash scripts/build.sh):
#   bash tests/kiem_song_song.sh
set -euo pipefail
cd "$(dirname "$0")/.."
PAR="${PAR:-build/miner_par}"
BLOCK=tests/data/block1.txt
D="${D:-4}"
lay() { grep "^$1=" "$BLOCK" | cut -d= -f2- | tr -d '\r'; }
TIEN_TO="$(lay timestamp)|$(lay prev_hash)|$(lay data)|"
KHONG="$(printf '0%.0s' $(seq 1 "$D"))"
dat=0; truot=0
for cach in xenke lo; do
    for p in 1 2 4 8 16; do
        for ts in 1 7 1000 10000000; do
            dong="$("$PAR" "$BLOCK" "$D" "$p" "$cach" "$ts" 2>/dev/null)" || { truot=$((truot+1)); continue; }
            nonce="$(echo "$dong" | cut -d, -f6)"
            hash="$(echo "$dong" | cut -d, -f12)"
            tinh="$(printf '%s%s' "$TIEN_TO" "$nonce" | sha256sum | cut -d' ' -f1)"
            if [ "$tinh" = "$hash" ] && [ "${hash:0:$D}" = "$KHONG" ]; then
                dat=$((dat+1))
            else
                echo "SAI: $cach p=$p tham_so=$ts nonce=$nonce"; truot=$((truot+1))
            fi
        done
    done
done
echo "Ket qua: $dat dat, $truot truot"
[ "$truot" -eq 0 ]
