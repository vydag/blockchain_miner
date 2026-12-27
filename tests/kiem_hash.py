#!/usr/bin/env python3
# kiem_hash.py: băm lại mọi Nonce ghi trong các CSV thực nghiệm bằng hashlib của Python
#   và đối chiếu với cột hash, kiểm tra đủ D chữ số 0 ở đầu.
# Cách dùng (ở thư mục gốc dự án):  python3 tests/kiem_hash.py
# Bỏ qua phép đo phần cứng và đo SHA-256 (các CSV đó không có Nonce và hash).
import csv, glob, hashlib, os, sys

goc = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
tep = ['results/raw/thuc_nghiem.csv', 'results/raw/quet_D5.csv', 'results/raw/quet_D6.csv',
       'results/raw/quet_D7.csv', 'results/raw/moi_so_luong.csv', 'results/raw/block2.csv',
       'results/tai_nen/tai_nen.csv'] + [f'results/nhieu_block/block_{i}.csv' for i in range(1, 11)]

def tien_to(duong_dan):
    truong = {}
    with open(os.path.join(goc, duong_dan), encoding='utf-8') as f:
        for dong in f:
            if '=' in dong and not dong.startswith('#'):
                k, v = dong.rstrip('\r\n').split('=', 1)
                truong[k] = v
    return f"{truong['timestamp']}|{truong['prev_hash']}|{truong['data']}|"

tong = sai = 0
for t in tep:
    with open(os.path.join(goc, t), encoding='utf-8') as f:
        for r in csv.DictReader(f):
            h = hashlib.sha256((tien_to(r['file_block']) + r['nonce']).encode()).hexdigest()
            tong += 1
            if h != r['hash'] or not h.startswith('0' * int(r['D'])):
                sai += 1
                print('SAI:', t, r['nhom'], r['lan_chay'], r['che_do'], r['nonce'])
print(f'Da kiem {tong} lan chay, {sai} sai')
sys.exit(1 if sai else 0)
