#include "../src/miner/pow.h"

#include <stdio.h>
#include <string.h>

static int so_dat = 0, so_truot = 0;   // đếm số phép thử đạt và trượt

// In [DAT] hoặc [TRUOT] cho một phép thử và cộng vào bộ đếm.
static void kiem_tra(int dieu_kien, const char *ten)
{
    if (dieu_kien) { so_dat++;   printf("  [DAT]   %s\n", ten); }
    else           { so_truot++; printf("  [TRUOT] %s\n", ten); }
}

int main(void)
{
    unsigned char h[HASH_BYTES];
    char hex[HASH_HEX_LEN + 1];

    printf("1. Bam SHA-256\n");
    pow_hash("hello", 5, h);
    pow_hex(h, hex);
    printf("     sha256(\"hello\") = %s\n", hex);
    kiem_tra(strcmp(hex, "2cf24dba5fb0a30e26e83b2ac5b9e29e1b161e5c1fa7425e73043362938b9824") == 0,
             "hash cua \"hello\" khop gia tri chuan");
    pow_hash("", 0, h);
    pow_hex(h, hex);
    kiem_tra(strcmp(hex, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") == 0,
             "hash cua chuoi rong khop gia tri chuan");

    printf("2. Kiem tra do kho tren mang byte tu dat\n");
    // 00 00 0f ab ... -> hex "00000fab..." : có đúng 5 chữ số 0 ở đầu.
    unsigned char a[HASH_BYTES] = {0x00, 0x00, 0x0f, 0xab};
    kiem_tra(pow_dat_do_kho(a, 5) == 1, "00000fab.. dat D = 5");
    kiem_tra(pow_dat_do_kho(a, 6) == 0, "00000fab.. khong dat D = 6");
    kiem_tra(pow_dem_so_0(a) == 5, "00000fab.. dem duoc 5 so 0");
    // 0a ... -> hex "0a..." : 1 chữ số 0 (nửa cao bằng 0, nửa thấp là a).
    unsigned char b[HASH_BYTES] = {0x0a};
    kiem_tra(pow_dat_do_kho(b, 1) == 1 && pow_dat_do_kho(b, 2) == 0, "0a.. dat D = 1, khong dat D = 2");
    // 10 ... -> hex "10..." : chữ số đầu là 1, không có số 0 nào ở đầu.
    unsigned char c[HASH_BYTES] = {0x10};
    kiem_tra(pow_dat_do_kho(c, 1) == 0 && pow_dem_so_0(c) == 0, "10.. khong dat D = 1");
    kiem_tra(pow_dat_do_kho(c, 0) == 1, "D = 0 thi hash nao cung dat");
    unsigned char toan_0[HASH_BYTES] = {0};
    kiem_tra(pow_dem_so_0(toan_0) == 64 && pow_dat_do_kho(toan_0, 64) == 1, "hash toan 0 dat D = 64");
    kiem_tra(pow_dat_do_kho(toan_0, 65) == 0 && pow_dat_do_kho(toan_0, -1) == 0, "D ngoai 0..64 bi tu choi");

    printf("3. Xac minh block da dao (dap an chuan tinh bang Python)\n");
    Block blk;
    if (block_read("tests/data/block1.txt", &blk) != 0) {
        printf("  Khong doc duoc tests/data/block1.txt - hay chay tu thu muc goc cua kho\n");
        return 1;
    }
    // Với block1, nonce nhỏ nhất đạt D = 4 là 38911.
    blk.nonce = 38911;
    strcpy(blk.hash, "00002f963cb0ab65b0a2782db710f6dd8ddb1a6fc01032d0042f513c2b40a56e");
    kiem_tra(pow_xac_minh(&blk, 4) == 1, "block1, nonce 38911 hop le voi D = 4");
    kiem_tra(pow_xac_minh(&blk, 5) == 0, "block1, nonce 38911 khong dat D = 5");
    // Sửa nonce mà giữ nguyên hash: phải bị phát hiện.
    blk.nonce = 38912;
    kiem_tra(pow_xac_minh(&blk, 4) == 0, "sua nonce thi xac minh that bai");
    // Sửa một ký tự của data: hash tính lại khác hẳn, phải bị phát hiện.
    blk.nonce = 38911;
    blk.data[0] = 'B';
    kiem_tra(pow_xac_minh(&blk, 4) == 0, "sua data thi xac minh that bai");

    printf("\nKet qua: %d dat, %d truot\n", so_dat, so_truot);
    return so_truot == 0 ? 0 : 1;   // mã thoát 0 = mọi phép thử đều đạt
}
