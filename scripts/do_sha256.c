// do_sha256.c – so sánh ba cách gọi SHA-256 của OpenSSL khi số luồng tăng.
// Mỗi luồng băm cùng một số chuỗi, nên nếu mở rộng tốt thì thời gian gần như không đổi.
// In ra stdout dạng CSV, chạy bằng scripts/do_sha256.sh.

#define OPENSSL_SUPPRESS_DEPRECATED
#include <omp.h>
#include <openssl/evp.h>
#include <openssl/sha.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DAI 105   // xấp xỉ độ dài chuỗi đem băm của block1

static const char *TEN[] = {"SHA256", "Init_Update_Final", "EVP"};

int main(int argc, char **argv)
{
    if (argc != 5) {
        fprintf(stderr, "Cach dung: %s <lan> <cach 0|1|2> <so_luong> <so_bam_moi_luong>\n", argv[0]);
        return 2;
    }
    const int lan = atoi(argv[1]), cach = atoi(argv[2]), p = atoi(argv[3]);
    const long n = atol(argv[4]);
    if (cach < 0 || cach > 2 || p < 1 || n < 1) return 2;

    EVP_MD *md = EVP_MD_fetch(NULL, "SHA256", NULL);
    unsigned tong = 0;   // dùng kết quả băm để trình biên dịch không bỏ vòng lặp
    double t0 = 0;

    #pragma omp parallel num_threads(p) reduction(+:tong)
    {
        unsigned char chuoi[DAI], h[32];
        memset(chuoi, 'x', sizeof chuoi);
        EVP_MD_CTX *ctx = EVP_MD_CTX_new();

        #pragma omp barrier
        #pragma omp single
        t0 = omp_get_wtime();

        for (long i = 0; i < n; i++) {
            memcpy(chuoi, &i, sizeof i);
            if (cach == 0) {
                SHA256(chuoi, DAI, h);
            } else if (cach == 1) {
                SHA256_CTX c;
                SHA256_Init(&c);
                SHA256_Update(&c, chuoi, DAI);
                SHA256_Final(h, &c);
            } else {
                EVP_DigestInit_ex2(ctx, md, NULL);
                EVP_DigestUpdate(ctx, chuoi, DAI);
                EVP_DigestFinal_ex(ctx, h, NULL);
            }
            tong += h[0];
        }
        EVP_MD_CTX_free(ctx);
    }
    double t = omp_get_wtime() - t0;
    EVP_MD_free(md);

    printf("%d,%s,%d,%ld,%.6f,%.0f\n", lan, TEN[cach], p, n, t, (double)n * p / t);
    return tong == 0xFFFFFFFFu;
}
