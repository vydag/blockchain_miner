// block.h – Cấu trúc block và các hàm đọc/ghi/ghép chuỗi block.
// Block gồm các trường CỐ ĐỊNH (timestamp, prev_hash, data) và hai trường thu được sau khi đào (nonce, hash).
// Chuỗi đem băm cho mỗi lần thử nonce có dạng: "<timestamp>|<prev_hash>|<data>|<nonce>"
// Phần "<timestamp>|<prev_hash>|<data>|" (tiền tố) chỉ ghép 1 lần mỗi lần thử chỉ nối thêm nonce vào sau tiền tố.

#ifndef BLOCK_H
#define BLOCK_H

#include <stddef.h>
#include <stdio.h>

#define HASH_HEX_LEN 64   // SHA-256 = 32 byte = 64 ký tự hex
#define DATA_MAX     256  // độ dài tối đa của trường data

typedef struct {
    long long          timestamp;                // mốc thời gian cố định, đọc từ file
    char               prev_hash[HASH_HEX_LEN + 1];
    char               data[DATA_MAX + 1];
    unsigned long long nonce;                    
    char               hash[HASH_HEX_LEN + 1];   
} Block;

// Đọc block từ file văn bản dạng key=value.
// Bắt buộc: timestamp, prev_hash, data. Tùy chọn: nonce, hash.
// Trả về 0 nếu thành công, -1 nếu lỗi
int block_read(const char *path, Block *b);

// Ghi block ra file cùng định dạng key=value (kèm nonce, hash nếu đã có).
// Trả về 0 nếu thành công, -1 nếu lỗi.
int block_write(const char *path, const Block *b);

// In block ra màn hình
void block_print(FILE *out, const Block *b);

// Ghép tiền tố "<timestamp>|<prev_hash>|<data>|" vào buf.
// Trả về độ dài chuỗi (không tính '\0'), hoặc -1 nếu buf không đủ chỗ.
int block_prefix(const Block *b, char *buf, unsigned long long cap);

// Ghép "<tiền tố><nonce>" vào buf – gọi mỗi lần thử một nonce.
// Trả về độ dài chuỗi, hoặc -1 nếu buf không đủ chỗ.
int block_input(const char *prefix, int prefix_len,
                unsigned long long nonce, char *buf, unsigned long long cap);

// Kích thước buf đủ dùng cho block_prefix và block_input:
// 20 (timestamp) + 64 (prev_hash) + DATA_MAX + 20 (nonce) + 3 dấu '|' + '\0'
#define BLOCK_INPUT_MAX (20 + HASH_HEX_LEN + DATA_MAX + 20 + 3 + 1)

#endif
