// pow.c – Cài đặt các hàm khai báo trong pow.h.

#include "pow.h"
#define OPENSSL_SUPPRESS_DEPRECATED   // dùng giao diện cấp thấp, tránh cảnh báo deprecated
#include <openssl/sha.h>
#include <string.h>

void pow_hash(const char *input, int len, unsigned char out[HASH_BYTES]) // ham bam
{
    SHA256_CTX ctx;
    SHA256_Init(&ctx);
    SHA256_Update(&ctx, input, (size_t)len);
    SHA256_Final(out, &ctx);
}

int pow_dat_do_kho(const unsigned char h[HASH_BYTES], int D)
{
    if (D < 0 || D > 2 * HASH_BYTES) return 0;
    // Chữ số hex thứ k (đếm từ 0) nằm ở byte k/2:
    //   k chẵn -> nửa cao (4 bit đầu) của byte, k lẻ -> nửa thấp (4 bit sau).
    for (int k = 0; k < D; k++) {
        unsigned char b = h[k / 2];
        unsigned char nua = (k % 2 == 0) ? (unsigned char)(b >> 4) : (unsigned char)(b & 0x0F);
        if (nua != 0) return 0;   // gặp chữ số khác 0 là dừng ngay k xét tiếp
    }
    return 1;
}

int pow_dem_so_0(const unsigned char h[HASH_BYTES])
{
    int dem = 0;
    while (dem < 2 * HASH_BYTES && pow_dat_do_kho(h, dem + 1)) dem++;
    return dem;
}

void pow_hex(const unsigned char h[HASH_BYTES], char out[HASH_HEX_LEN + 1])
{
    static const char chu_so[] = "0123456789abcdef";
    for (int i = 0; i < HASH_BYTES; i++) {
        out[2 * i]     = chu_so[h[i] >> 4];
        out[2 * i + 1] = chu_so[h[i] & 0x0F];
    }
    out[HASH_HEX_LEN] = '\0';
}

int pow_xac_minh(const Block *b, int D)
{
    char tien_to[BLOCK_INPUT_MAX], chuoi[BLOCK_INPUT_MAX];
    int lp = block_prefix(b, tien_to, sizeof tien_to);
    if (lp < 0) return 0;
    int n = block_input(tien_to, lp, b->nonce, chuoi, sizeof chuoi);
    if (n < 0) return 0;

    unsigned char h[HASH_BYTES];
    char hex[HASH_HEX_LEN + 1];
    pow_hash(chuoi, n, h);
    pow_hex(h, hex);
    // Hash ghi trong block phải trùng hash tính lại, và phải đạt độ khó.
    return strcmp(hex, b->hash) == 0 && pow_dat_do_kho(h, D);
}
