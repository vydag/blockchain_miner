// miner_chain.c – đào nối tiếp nhiều block, block sau lấy hash của block trước làm prev_hash.

#include "block.h"
#include "dong_ho.h"
#include "pow.h"

#include <errno.h>
#include <limits.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CSV_HEADER "che_do,file_block,D,so_block,so_luong,tham_so,tong_lan_thu,t_tinh_s,toc_do_hash_s,hash_cuoi"

#define D_TOI_DA        15
#define SO_BLOCK_TOI_DA 1000
#define SO_LUONG_TOI_DA 256
#define K_MAC_DINH      1000ULL
#define C_MAC_DINH      10000ULL

static void huong_dan(const char *ten)
{
    fprintf(stderr,
            "Cach dung: %s <file_block> <D> <so_block> <so_luong> <xenke|lo> [tham_so]\n"
            "           %s --header\n"
            "  D        : tu 1 den %d\n"
            "  so_block : tu 1 den %d\n"
            "  so_luong : tu 1 den %d\n"
            "  tham_so  : xenke -> K (mac dinh %llu), lo -> C (mac dinh %llu)\n",
            ten, ten, D_TOI_DA, SO_BLOCK_TOI_DA, SO_LUONG_TOI_DA, K_MAC_DINH, C_MAC_DINH);
}

static int doc_so_duong(const char *s, unsigned long long nho_nhat, unsigned long long lon_nhat, unsigned long long *out)
{
    if (*s == '\0' || *s == '-') return -1;
    char *het;
    errno = 0;
    unsigned long long v = strtoull(s, &het, 10);
    if (errno != 0 || *het != '\0' || v < nho_nhat || v > lon_nhat) return -1;
    *out = v;
    return 0;
}

// tìm nonce cho một block, phần này lấy từ miner_par.c.
// trả về 1 nếu tìm thấy. số luồng đặt trước bằng omp_set_num_threads.
// các biến found, lo_ke_tiep khai báo trong hàm nên sang block mới tự bắt đầu lại từ 0.
static int dao_mot_block(const char *tien_to, int lp, int D, int xen_ke, unsigned long long tham_so,
                         unsigned long long *kq_nonce, unsigned char kq_hash[HASH_BYTES],
                         unsigned long long *so_lan_thu, int *so_luong_thuc)
{
    unsigned long long gioi_han = (D + 3 <= D_TOI_DA) ? (1ULL << (4 * (D + 3))) : ULLONG_MAX;
    int found = 0;
    unsigned long long lo_ke_tiep = 0;
    unsigned long long tong_lan_thu = 0;

    #pragma omp parallel reduction(+:tong_lan_thu)
    {
        const int t = omp_get_thread_num();
        const int so_luong = omp_get_num_threads();
        char chuoi[BLOCK_INPUT_MAX];
        unsigned char h[HASH_BYTES];
        unsigned long long dem = 0;

        #pragma omp single
        *so_luong_thuc = so_luong;

        if (xen_ke) {
            for (unsigned long long nonce = (unsigned long long)t; nonce < gioi_han;
                 nonce += (unsigned long long)so_luong) {
                if (dem % tham_so == 0) {
                    int da_xong;
                    #pragma omp atomic read
                    da_xong = found;
                    if (da_xong) break;
                }
                int n = block_input(tien_to, lp, nonce, chuoi, sizeof chuoi);
                pow_hash(chuoi, n, h);
                dem++;
                if (pow_dat_do_kho(h, D)) {
                    #pragma omp critical(ghi_ket_qua)
                    {
                        if (!found) {   // chỉ luồng tìm thấy đầu tiên được ghi
                            *kq_nonce = nonce;
                            memcpy(kq_hash, h, HASH_BYTES);
                            #pragma omp atomic write
                            found = 1;
                        }
                    }
                    break;
                }
            }
        } else {
            for (;;) {
                int da_xong;
                #pragma omp atomic read
                da_xong = found;
                if (da_xong) break;

                unsigned long long k;
                #pragma omp atomic capture
                k = lo_ke_tiep++;

                unsigned long long dau = k * tham_so;
                if (dau >= gioi_han || k > gioi_han / tham_so) break;
                unsigned long long cuoi = dau + tham_so;
                if (cuoi > gioi_han) cuoi = gioi_han;

                for (unsigned long long nonce = dau; nonce < cuoi; nonce++) {
                    int n = block_input(tien_to, lp, nonce, chuoi, sizeof chuoi);
                    pow_hash(chuoi, n, h);
                    dem++;
                    if (pow_dat_do_kho(h, D)) {
                        #pragma omp critical(ghi_ket_qua)
                        {
                            if (!found) {
                                *kq_nonce = nonce;
                                memcpy(kq_hash, h, HASH_BYTES);
                                #pragma omp atomic write
                                found = 1;
                            }
                        }
                        break;
                    }
                }
            }
        }
        tong_lan_thu += dem;
    }   

    *so_lan_thu = tong_lan_thu;
    return found;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--header") == 0) {
        printf("%s\n", CSV_HEADER);
        return 0;
    }
    if (argc < 6 || argc > 7) {
        huong_dan(argv[0]);
        return 2;
    }

    const char *file_block = argv[1];
    unsigned long long D_ull, n_ull, p_ull, tham_so;
    if (doc_so_duong(argv[2], 1, D_TOI_DA, &D_ull) != 0 ||
        doc_so_duong(argv[3], 1, SO_BLOCK_TOI_DA, &n_ull) != 0 ||
        doc_so_duong(argv[4], 1, SO_LUONG_TOI_DA, &p_ull) != 0) {
        fprintf(stderr, "D, so_block hoac so_luong khong hop le\n");
        huong_dan(argv[0]);
        return 2;
    }
    int xen_ke;
    if (strcmp(argv[5], "xenke") == 0) {
        xen_ke = 1;
    } else if (strcmp(argv[5], "lo") == 0) {
        xen_ke = 0;
    } else {
        fprintf(stderr, "Cach chia phai la 'xenke' hoac 'lo', khong phai '%s'\n", argv[5]);
        huong_dan(argv[0]);
        return 2;
    }
    tham_so = xen_ke ? K_MAC_DINH : C_MAC_DINH;
    if (argc == 7 && doc_so_duong(argv[6], 1, 1ULL << 40, &tham_so) != 0) {
        fprintf(stderr, "tham_so khong hop le: '%s'\n", argv[6]);
        huong_dan(argv[0]);
        return 2;
    }
    const int D = (int)D_ull;
    const int so_block = (int)n_ull;

    // block đầu đọc từ file, các block sau sinh ra từ block trước
    Block b;
    if (block_read(file_block, &b) != 0) return 1;
    omp_set_num_threads((int)p_ull);

    unsigned long long tong_lan_thu = 0;
    double t_tinh = 0;          // chỉ cộng thời gian đào, không tính phần in
    int so_luong_thuc = 0;

    for (int i = 1; i <= so_block; i++) {
        char tien_to[BLOCK_INPUT_MAX];
        int lp = block_prefix(&b, tien_to, sizeof tien_to);   // tiền tố có prev_hash hiện tại
        if (lp < 0) {
            fprintf(stderr, "Tien to qua dai\n");
            return 1;
        }

        unsigned long long kq_nonce = 0, so_lan_thu = 0;
        unsigned char kq_hash[HASH_BYTES];
        double t0 = dong_ho_giay();
        int tim_thay = dao_mot_block(tien_to, lp, D, xen_ke, tham_so,
                                     &kq_nonce, kq_hash, &so_lan_thu, &so_luong_thuc);
        double t1 = dong_ho_giay();
        if (!tim_thay) {
            fprintf(stderr, "Block %d: khong tim thay nonce\n", i);
            return 1;
        }
        t_tinh += t1 - t0;
        tong_lan_thu += so_lan_thu;

        b.nonce = kq_nonce;
        pow_hex(kq_hash, b.hash);
        if (!pow_xac_minh(&b, D)) {
            fprintf(stderr, "LOI: block %d khong qua buoc xac minh\n", i);
            return 1;
        }
        fprintf(stderr, "block %d: prev = %.16s..., nonce = %llu, hash = %.16s..., %.3f s\n",
                i, b.prev_hash, b.nonce, b.hash, t1 - t0);

        // nối sang block sau: hash vừa đào thành prev_hash, data giữ nguyên
        if (i < so_block) {
            strcpy(b.prev_hash, b.hash);
            b.timestamp += 60;
            b.hash[0] = '\0';
        }
    }

    double toc_do = (t_tinh > 0) ? (double)tong_lan_thu / t_tinh : 0.0;
    const char *ten_cach = xen_ke ? "xenke" : "lo";

    fprintf(stderr, "%d block, tong so lan thu = %llu, thoi gian tinh = %.6f s, toc do = %.0f hash/s\n",
            so_block, tong_lan_thu, t_tinh, toc_do);

    printf("%s,%s,%d,%d,%d,%llu,%llu,%.6f,%.0f,%s\n",
           ten_cach, file_block, D, so_block, so_luong_thuc, tham_so, tong_lan_thu,
           t_tinh, toc_do, b.hash);
    return 0;
}
