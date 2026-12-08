// test_block.c – Kiểm thử module block.

#include "../src/miner/block.h"

#include <stdio.h>
#include <string.h>

static int so_dat = 0, so_truot = 0;   // đếm số phép thử đạt và trượt

// In [DAT] hoặc [TRUOT] cho một phép thử và cộng vào bộ đếm.
static void kiem_tra(int dieu_kien, const char *ten)
{
    if (dieu_kien) { so_dat++;   printf("  [DAT]   %s\n", ten); }
    else           { so_truot++; printf("  [TRUOT] %s\n", ten); }
}

// Viết một file tạm với nội dung cho sẵn, dùng cho các trường hợp lỗi.
static void viet_file(const char *path, const char *noi_dung)
{
    FILE *f = fopen(path, "w");
    if (f) { fputs(noi_dung, f); fclose(f); }
}

int main(void)
{
    Block b;
    char prefix[BLOCK_INPUT_MAX], buf[BLOCK_INPUT_MAX];

    printf("1. Doc block mau\n");
    kiem_tra(block_read("tests/data/block1.txt", &b) == 0, "doc block1.txt thanh cong");
    kiem_tra(b.timestamp == 1765094400LL, "timestamp dung");
    kiem_tra(strcmp(b.data, "Alice gui Bob 5 coin") == 0, "data dung");
    kiem_tra(b.hash[0] == '\0', "block chua dao thi hash rong");
    block_print(stdout, &b);

    printf("2. Ghep tien to va chuoi dem bam\n");
    int lp = block_prefix(&b, prefix, sizeof prefix);
    const char *mong_doi =
        "1765094400|0000000000000000000000000000000000000000000000000000000000000000|Alice gui Bob 5 coin|";
    kiem_tra(lp == (int)strlen(mong_doi) && strcmp(prefix, mong_doi) == 0, "tien to dung dinh dang");
    // Số cuối là giá trị lớn nhất của unsigned long long (2^64 - 1): nonce dài nhất có thể.
    unsigned long long cac_nonce[] = {0ULL, 1ULL, 1000ULL, 18446744073709551615ULL};
    for (int i = 0; i < 4; i++) {
        int n = block_input(prefix, lp, cac_nonce[i], buf, sizeof buf);
        printf("     nonce=%llu -> \"%s\" (dai %d)\n", cac_nonce[i], buf, n);
        kiem_tra(n == (int)strlen(buf) && strncmp(buf, prefix, (size_t)lp) == 0,
                 "do dai tra ve khop strlen va giu nguyen tien to");
    }
    kiem_tra(block_input(prefix, lp, 7, buf, 10) == -1, "buf qua nho thi tra ve -1");

    printf("3. Ghi roi doc lai (sau khi dao)\n");
    // Giả lập một block đã đào xong (nonce, hash bịa ra chỉ để thử đọc/ghi).
    Block da_dao = b;
    da_dao.nonce = 2077;
    strcpy(da_dao.hash, "0000f097a2d46416aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    kiem_tra(block_write("build/tmp_block.txt", &da_dao) == 0, "ghi file thanh cong");
    Block doc_lai;
    kiem_tra(block_read("build/tmp_block.txt", &doc_lai) == 0, "doc lai thanh cong");
    kiem_tra(doc_lai.nonce == 2077 && strcmp(doc_lai.hash, da_dao.hash) == 0
             && strcmp(doc_lai.data, da_dao.data) == 0 && doc_lai.timestamp == da_dao.timestamp,
             "doc lai giong het block da ghi");

    printf("4. Cac truong hop loi (thong bao loi in ra la binh thuong)\n");
    kiem_tra(block_read("tests/data/khong_ton_tai.txt", &b) == -1, "file khong ton tai");
    viet_file("build/tmp_loi.txt", "timestamp=1\nprev_hash=abc\ndata=x\n");
    kiem_tra(block_read("build/tmp_loi.txt", &b) == -1, "prev_hash khong du 64 ky tu");
    viet_file("build/tmp_loi.txt", "timestamp=1\ndata=x\n");
    kiem_tra(block_read("build/tmp_loi.txt", &b) == -1, "thieu prev_hash");
    // Dòng kết thúc bằng \r\n như file soạn trên Windows.
    viet_file("build/tmp_loi.txt",
              "timestamp=1\r\nprev_hash=0000000000000000000000000000000000000000000000000000000000000000\r\ndata=x\r\n");
    kiem_tra(block_read("build/tmp_loi.txt", &b) == 0 && strcmp(b.data, "x") == 0,
             "file xuong dong kieu Windows (CRLF) van doc dung");
    viet_file("build/tmp_loi.txt",
              "timestamp=1\nprev_hash=0000000000000000000000000000000000000000000000000000000000000000\ndata=a|b\n");
    kiem_tra(block_read("build/tmp_loi.txt", &b) == -1, "data chua '|' bi tu choi");

    printf("\nKet qua: %d dat, %d truot\n", so_dat, so_truot);
    return so_truot == 0 ? 0 : 1;   // mã thoát 0 = mọi phép thử đều đạt
}
