#!/usr/bin/env python3
# kiem_chuoi.py: kiểm lại hai chuỗi xuất hiện trong results/raw/chain.csv (D = 7, 5 block)
# nonce của từng block lấy từ lần đào lại hai chuỗi; ở đây chỉ băm lại và đối chiếu với CSV
# cách dùng (ở thư mục gốc dự án): python3 tests/kiem_chuoi.py
import csv, hashlib, os
GOC = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
CHUOI = {
    'chuỗi 1': [150877080, 104091639, 860945983, 82391612, 337008138],
    'chuỗi 2': [150877080, 104091639, 872748489, 394670324, 585612140],
}
b = dict(l.rstrip('\r\n').split('=', 1) for l in open(f'{GOC}/tests/data/block1.txt') if '=' in l and l[0] != '#')
cuoi = {}
for ten, ds in CHUOI.items():
    ts, prev = int(b['timestamp']), b['prev_hash']
    print(ten)
    for i, n in enumerate(ds, 1):
        h = hashlib.sha256(f"{ts}|{prev}|{b['data']}|{n}".encode()).hexdigest()
        assert h.startswith('0' * 7), (ten, i)
        print(f'  block {i}: prev {prev[:12]}  nonce {n:>9}  hash {h[:12]}')
        prev, ts = h, ts + 60
    cuoi[prev] = ten
dem = {}
for r in csv.DictReader(open(f'{GOC}/results/raw/chain.csv')):
    k = (cuoi[r['hash_cuoi']], r['che_do'], int(r['so_luong']))   # lỗi KeyError nếu có chuỗi lạ
    dem[k] = dem.get(k, 0) + 1
for k in sorted(dem): print(*k, dem[k], 'lần')
