// block.c – Cài đặt các hàm khai báo trong block.h.

#include "block.h"

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

// Xóa ký tự xuống dòng ở cuối chuỗi: cả '\n' của Linux lẫn '\r\n' của Windows.
static void cat_xuong_dong(char *s)
{
    unsigned long long n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[--n] = '\0';
    }
}

// Kiểm tra s có đúng 64 ký tự hex hay không.
static int la_hash_hex(const char *s)
{
    if (strlen(s) != HASH_HEX_LEN) return 0;
    for (int i = 0; i < HASH_HEX_LEN; i++) {
        if (!isxdigit((unsigned char)s[i])) return 0;
    }
    return 1;
}

// Đọc số nguyên không dấu 64 bit từ chuỗi; trả về 0 nếu hợp lệ, -1 nếu không.
static int doc_so(const char *s, unsigned long long *out)
{
    if (*s == '\0' || *s == '-') return -1;
    char *het;
    errno = 0;
    unsigned long long v = strtoull(s, &het, 10);
    if (errno != 0 || *het != '\0') return -1;   // tràn số, hoặc còn ký tự thừa phía sau
    *out = v;
    return 0;
}

int block_read(const char *path, Block *b)
{
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        fprintf(stderr, "block_read: khong mo duoc file '%s'\n", path);
        return -1;
    }

    memset(b, 0, sizeof *b);   // xóa sạch: nonce = 0, hash = "" cho tới khi đọc được
    int co_timestamp = 0, co_prev = 0, co_data = 0;
    char dong[512];
    int so_dong = 0;
    int loi = 0;

    while (fgets(dong, sizeof dong, f) != NULL) {
        so_dong++;
        // fgets không đọc hết dòng (dòng dài hơn bộ đệm) thì báo lỗi, không đọc tiếp.
        if (strchr(dong, '\n') == NULL && !feof(f)) {
            fprintf(stderr, "block_read: dong %d qua dai\n", so_dong);
            loi = 1;
            break;
        }
        cat_xuong_dong(dong);
        if (dong[0] == '\0' || dong[0] == '#') continue;   // bỏ qua dòng trống và dòng ghi chú

        // Tách "khoa=gia_tri" tại dấu '=' đầu tiên.
        char *bang = strchr(dong, '=');
        if (bang == NULL) {
            fprintf(stderr, "block_read: dong %d thieu dau '='\n", so_dong);
            loi = 1;
            break;
        }
        *bang = '\0';
        const char *khoa = dong;
        const char *gia_tri = bang + 1;

        if (strcmp(khoa, "timestamp") == 0) {
            unsigned long long v;
            if (doc_so(gia_tri, &v) != 0) {
                fprintf(stderr, "block_read: timestamp khong hop le\n");
                loi = 1;
                break;
            }
            b->timestamp = (long long)v;
            co_timestamp = 1;
        } else if (strcmp(khoa, "prev_hash") == 0) {
            if (!la_hash_hex(gia_tri)) {
                fprintf(stderr, "block_read: prev_hash phai gom dung 64 ky tu hex\n");
                loi = 1;
                break;
            }
            strcpy(b->prev_hash, gia_tri);
            co_prev = 1;
        } else if (strcmp(khoa, "data") == 0) {
            if (strlen(gia_tri) > DATA_MAX) {
                fprintf(stderr, "block_read: data dai hon %d ky tu\n", DATA_MAX);
                loi = 1;
                break;
            }
            // '|' là dấu ngăn cách các trường trong chuỗi đem băm, nên data không được chứa nó.
            if (strchr(gia_tri, '|') != NULL) {
                fprintf(stderr, "block_read: data khong duoc chua ky tu '|'\n");
                loi = 1;
                break;
            }
            strcpy(b->data, gia_tri);
            co_data = 1;
        } else if (strcmp(khoa, "nonce") == 0) {
            if (doc_so(gia_tri, &b->nonce) != 0) {
                fprintf(stderr, "block_read: nonce khong hop le\n");
                loi = 1;
                break;
            }
        } else if (strcmp(khoa, "hash") == 0) {
            if (!la_hash_hex(gia_tri)) {
                fprintf(stderr, "block_read: hash phai gom dung 64 ky tu hex\n");
                loi = 1;
                break;
            }
            strcpy(b->hash, gia_tri);
        } else {
            fprintf(stderr, "block_read: khoa la '%s' o dong %d\n", khoa, so_dong);
            loi = 1;
            break;
        }
    }
    fclose(f);

    if (loi) return -1;
    if (!co_timestamp || !co_prev || !co_data) {
        fprintf(stderr, "block_read: thieu truong bat buoc (timestamp, prev_hash, data)\n");
        return -1;
    }
    return 0;
}

int block_write(const char *path, const Block *b)
{
    FILE *f = fopen(path, "w");
    if (f == NULL) {
        fprintf(stderr, "block_write: khong ghi duoc file '%s'\n", path);
        return -1;
    }
    fprintf(f, "timestamp=%lld\n", b->timestamp);
    fprintf(f, "prev_hash=%s\n", b->prev_hash);
    fprintf(f, "data=%s\n", b->data);
    if (b->hash[0] != '\0') {   // chỉ ghi nonce và hash khi block đã đào xong
        fprintf(f, "nonce=%llu\n", b->nonce);
        fprintf(f, "hash=%s\n", b->hash);
    }
    if (fclose(f) != 0) {
        fprintf(stderr, "block_write: loi khi dong file '%s'\n", path);
        return -1;
    }
    return 0;
}

void block_print(FILE *out, const Block *b)
{
    fprintf(out, "timestamp : %lld\n", b->timestamp);
    fprintf(out, "prev_hash : %s\n", b->prev_hash);
    fprintf(out, "data      : %s\n", b->data);
    if (b->hash[0] != '\0') {
        fprintf(out, "nonce     : %llu\n", b->nonce);
        fprintf(out, "hash      : %s\n", b->hash);
    } else {
        fprintf(out, "chua dao\n");
    }
}

int block_prefix(const Block *b, char *buf, unsigned long long cap)
{
    int n = snprintf(buf, cap, "%lld|%s|%s|", b->timestamp, b->prev_hash, b->data);
    // snprintf trả về độ dài thực của chuỗi; n >= cap nghĩa là đã bị cắt bớt.
    if (n < 0 || (unsigned long long)n >= cap) return -1;
    return n;
}

int block_input(const char *prefix, int prefix_len, unsigned long long nonce, char *buf, unsigned long long cap)
{
    if ((unsigned long long)prefix_len >= cap) return -1;
    memcpy(buf, prefix, (unsigned long long)prefix_len);   // chép tiền tố đã ghép sẵn, không ghép lại từ đầu
    int m = snprintf(buf + prefix_len, cap - (unsigned long long)prefix_len, "%llu", nonce);
    if (m < 0 || (unsigned long long)(prefix_len + m) >= cap) return -1;
    return prefix_len + m;
}
