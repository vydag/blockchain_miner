// miner_seq.c đào block tuần tự: duyệt từng nonce đến khi thỏa mãn điều kiện độ khó D 
// Lệnh chạy:
// ./miner_seq <file_block> <D> [file_ket_qua]
// ./miner_seq --header (chỉ in dòng tiêu đề của CSV)
// Ví dụ:
// ./build/miner_seq tests/data/block1.txt 5
// ./build/miner_seq tests/data/block1.txt 5 build/block1_da_dao.txt
#include "block.h"
#include "dong_ho.h"
#include "pow.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CSV_HEADER "che_do,file_block,D,so_luong,tham_so,nonce,so_lan_thu,t_io_s,t_khoi_tao_s,t_tinh_s,toc_do_hash_s,hash"

#define D_TOI_DA 15   

// in hướng dẫn ra stderr khi nhập sai tham số
static void huong_dan(const char *ten)
{
    fprintf(stderr,
            "Cach dung: %s <file_block> <D> [file_ket_qua]\n"
            "           %s --header\n"
            "  D: so chu so hex '0' bat buoc o dau hash, tu 1 den %d\n",
            ten, ten, D_TOI_DA);
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--header") == 0) {
        printf("%s\n", CSV_HEADER);
        return 0;
    }
    if (argc < 3 || argc > 4) {
        huong_dan(argv[0]);
        return 2;
    }
    const char *file_block = argv[1];
    const char *file_ket_qua = (argc == 4) ? argv[3] : NULL;

    // đọc D và kiểm tra hợp lệ: phải là số nguyên, không có ký tự thừa, nằm trong 1...D_TOI_DA.
    char *het;
    errno = 0;
    long D = strtol(argv[2], &het, 10);
    if (errno != 0 || *het != '\0' || D < 1 || D > D_TOI_DA) {
        fprintf(stderr, "Do kho D khong hop le: '%s'\n", argv[2]);
        huong_dan(argv[0]);
        return 2;
    }

    //đọc block từ file
    double t0 = dong_ho_giay();
    Block b;
    if (block_read(file_block, &b) != 0) return 1;
    double t1 = dong_ho_giay();

    //khởi tạo tiền tố
    char tien_to[BLOCK_INPUT_MAX];
    int lp = block_prefix(&b, tien_to, sizeof tien_to);
    if (lp < 0) {
        fprintf(stderr, "Tien to qua dai\n");
        return 1;
    }
    //giới hạn = 16^(D+3) vượt mức này khả năng có lỗi, đặt giới hạn để tránh chạy mãi khi có lỗi
    unsigned long long gioi_han = (D + 3 <= D_TOI_DA) ? (1ULL << (4 * (D + 3))) : ULLONG_MAX;
    double t2 = dong_ho_giay();

    //vòng lặp đào
    char chuoi[BLOCK_INPUT_MAX];
    unsigned char h[HASH_BYTES];
    unsigned long long nonce = 0;
    int tim_thay = 0;
    for (nonce = 0; nonce < gioi_han; nonce++) {
        int n = block_input(tien_to, lp, nonce, chuoi, sizeof chuoi);   
        pow_hash(chuoi, n, h);                                          // hàm băm
        if (pow_dat_do_kho(h, (int)D)) {                                // đủ D chữ số 0?
            tim_thay = 1;
            break;
        }
    }
    double t3 = dong_ho_giay();

    if (!tim_thay) {
        fprintf(stderr, "Khong tim thay nonce sau %llu lan thu (gioi han) - kiem tra lai code\n", gioi_han);
        return 1;
    }
    unsigned long long so_lan_thu = nonce + 1; 
    //ghi kết quả vào block
    b.nonce = nonce;
    pow_hex(h, b.hash);

    // ghi block đã đào ra file
    double t4 = dong_ho_giay();
    if (file_ket_qua != NULL && block_write(file_ket_qua, &b) != 0) return 1;
    double t5 = dong_ho_giay();

    //kiểm chứng lại hash đào được
    if (!pow_xac_minh(&b, (int)D)) {
        fprintf(stderr, "LOI: ket qua khong qua buoc xac minh\n");
        return 1;
    }

    double t_io = (t1 - t0) + (t5 - t4);
    double t_khoi_tao = t2 - t1;
    double t_tinh = t3 - t2;
    double toc_do = (t_tinh > 0) ? (double)so_lan_thu / t_tinh : 0.0;

    // Phần cho người đọc -> stderr.
    fprintf(stderr, "Tim thay nonce = %llu sau %llu lan thu\n", nonce, so_lan_thu);
    fprintf(stderr, "hash  = %s (%d chu so 0 o dau)\n", b.hash, pow_dem_so_0(h));
    fprintf(stderr, "Thoi gian tinh = %.6f s, toc do = %.0f hash/s\n", t_tinh, toc_do);

    //in dữ liệu -> stdout để các script dễ tổng hợp
    printf("seq,%s,%ld,1,0,%llu,%llu,%.6f,%.6f,%.6f,%.0f,%s\n",
           file_block, D, nonce, so_lan_thu, t_io, t_khoi_tao, t_tinh, toc_do, b.hash);
    return 0;
}
