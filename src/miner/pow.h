// pow.h – Proof of Work: băm SHA-256 và kiểm tra độ khó.
// Luật độ khó: hash (viết dạng 64 chữ số hex) phải bắt đầu bằng ít nhất D chữ số '0'. 
// Mỗi chữ số hex = 4 bit, nên D chữ số 0 = 4·D bit 0.
// trung bình cần thử 16^D nonce mới trúng.

#ifndef POW_H
#define POW_H

#include "block.h"

#define HASH_BYTES 32   // SHA-256 cho ra 32 byte

// Băm chuỗi input (dài len byte) bằng SHA-256 của OpenSSL, ghi 32 byte vào out.
void pow_hash(const char *input, int len, unsigned char out[HASH_BYTES]);

// Trả về 1 nếu hash bắt đầu bằng ít nhất D chữ số hex '0', ngược lại 0.
// Xét thẳng từng nửa byte, không đổi sang chuỗi hex (nhanh hơn nhiều).
// D hợp lệ: 0..64.
int pow_dat_do_kho(const unsigned char h[HASH_BYTES], int D);

// Đếm số chữ số hex '0' ở đầu hash (0..64). Dùng để in kết quả và kiểm thử.
int pow_dem_so_0(const unsigned char h[HASH_BYTES]);

// Đổi 32 byte hash sang chuỗi 64 ký tự hex (thường) + '\0'.
void pow_hex(const unsigned char h[HASH_BYTES], char out[HASH_HEX_LEN + 1]);

// Kiểm chứng một block đã đào: băm lại "tiền tố + nonce", so với b->hash,
// và kiểm tra hash có đủ D chữ số 0. Trả về 1 nếu hợp lệ, 0 nếu không.
int pow_xac_minh(const Block *b, int D);

#endif
