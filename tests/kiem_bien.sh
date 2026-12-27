#!/usr/bin/env bash
# kiem_bien.sh: kiểm các tình huống biên của miner_par (không đo thời gian)
#   1. thay pow.c bằng hàm đếm, mọi nonce đều không hợp lệ: phải thử mỗi nonce trong [0, 16^(D+3)) đúng một lần
#   2. độ khó thấp, 16 luồng, nhiều luồng tìm thấy cùng lúc: hash ghi lại phải khớp nonce
#   3. các biểu thức biên của hai vòng lặp ở gần 2^64 (ứng với D >= 13)
set -euo pipefail
cd "$(dirname "$0")/.."
S=src/miner; B=$PWD/tests/data/block1.txt; mkdir -p build/bien
gcc -O2 -fopenmp -I$S $S/miner_par.c $S/block.c tests/kiem_bien_dem.c -o build/bien/dem
gcc -O2 -fopenmp -I$S $S/miner_par.c $S/block.c $S/pow.c -o build/bien/par -lcrypto
gcc -O2 tests/kiem_bien_tran.c -o build/bien/tran
tot=0; bad=0
for D in 1 2; do
    export GH=$((16 ** (D + 3)))
    for p in 1 2 3 5 7 8 12 16 33; do for m in xenke lo; do for t in 1 7 1000 4096 10000 65535 65536 65537 5000000; do
        [ "$m$t$D" = lo12 ] && continue      # lô 1 nonce ở D=2 chạy lâu, bỏ qua
        o=$(build/bien/dem "$B" $D $p $m $t 2>/dev/null) || true
        tot=$((tot + 1))
        [ "$o" = "thieu=0 trung=0 ngoai=0" ] || { bad=$((bad + 1)); echo "D=$D p=$p $m $t: $o"; }
    done; done; done
done
echo "1. quet het mien: $tot cau hinh, sai $bad"
cp tests/kiem_bien_lap.py build/bien/; (cd build/bien && echo -n "2. " && python3 kiem_bien_lap.py "$B")
echo "3. bien 64 bit"; build/bien/tran
