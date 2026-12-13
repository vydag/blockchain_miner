// miner_par.c đào block tuần tự, chia theo dữ liệu bằng 2 cách:
//  xen kẽ : chia xen kẽ TĨNH. Luồng t (trong p luồng) thử t, t+p, t+2p, ...
//          Cứ K lần thử thì đọc cờ found một lần (K = tham_so, mặc định 1000).
//   lô    : chia theo lô động. Có một bộ đếm lô dùng chung; luồng nào rảnh thì lấy
//           lô kế tiếp gồm C nonce liên tiếp [k*C, (k+1)*C) (C = tham số, mặc định 10000).
//           Đọc cờ found mỗi khi bắt đầu một lô mới.
//
// Luồng nào tìm thấy nonce hợp lệ trước thì kết quả của luồng đó được lấy
// Cách dùng:
//   ./miner_par <file_block> <D> <so_luong> <xenke|lo> [tham_so] [file_ket_qua]
//   ./miner_par --header
// Ví dụ:
//   ./build/miner_par tests/data/block1.txt 6 8 xenke
//   ./build/miner_par tests/data/block1.txt 6 8 lo 1000


#include "block.h"
#include "dong_ho.h"
#include "pow.h"

#include <errno.h>
#include <limits.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CSV_HEADER "che_do,file_block,D,so_luong,tham_so,nonce,so_lan_thu,t_io_s,t_khoi_tao_s,t_tinh_s,toc_do_hash_s,hash"

#define D_TOI_DA        15
#define SO_LUONG_TOI_DA 256       // số luồng tối đa
#define K_MAC_DINH      1000ULL   // xenke: đọc cờ found sau mỗi 1000 lần thử
#define C_MAC_DINH      10000ULL  // lo: mỗi lô 10000 nonce

static void huong_dan(const char *ten)
{
    fprintf(stderr,
            "Cach dung: %s <file_block> <D> <so_luong> <xenke|lo> [tham_so] [file_ket_qua]\n"
            "           %s --header\n"
            "  D        : so chu so hex '0' bat buoc o dau hash, tu 1 den %d\n"
            "  so_luong : so luong OpenMP, tu 1 den %d\n"
            "  tham_so  : xenke -> K (doc co found moi K lan thu, mac dinh %llu)\n"
            "             lo    -> C (so nonce moi lo, mac dinh %llu)\n",
            ten, ten, D_TOI_DA, SO_LUONG_TOI_DA, K_MAC_DINH, C_MAC_DINH);
}

//đọc số nguyên dương từ chuỗi; trả về 0 nếu hợp lệ và nằm trong [nho_nhat, lon_nhat].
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

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--header") == 0) {
        printf("%s\n", CSV_HEADER);
        return 0;
    }
    if (argc < 5 || argc > 7) {
        huong_dan(argv[0]);
        return 2;
    }

    //đọc và kiểm tra tham số dòng lệnh
    const char *file_block = argv[1];
    unsigned long long D_ull, p_ull, tham_so;
    if (doc_so_duong(argv[2], 1, D_TOI_DA, &D_ull) != 0) {
        fprintf(stderr, "Do kho D khong hop le: '%s'\n", argv[2]);
        huong_dan(argv[0]);
        return 2;
    }
    if (doc_so_duong(argv[3], 1, SO_LUONG_TOI_DA, &p_ull) != 0) {
        fprintf(stderr, "So luong khong hop le: '%s'\n", argv[3]);
        huong_dan(argv[0]);
        return 2;
    }
    int xen_ke;   // 1 = xen kẽ, 0 = lô
    if (strcmp(argv[4], "xenke") == 0) {
        xen_ke = 1;
    } else if (strcmp(argv[4], "lo") == 0) {
        xen_ke = 0;
    } else {
        fprintf(stderr, "Cach chia phai la 'xenke' hoac 'lo', khong phai '%s'\n", argv[4]);
        huong_dan(argv[0]);
        return 2;
    }
    tham_so = xen_ke ? K_MAC_DINH : C_MAC_DINH;
    if (argc >= 6 && doc_so_duong(argv[5], 1, 1ULL << 40, &tham_so) != 0) {
        fprintf(stderr, "tham_so khong hop le: '%s'\n", argv[5]);
        huong_dan(argv[0]);
        return 2;
    }
    const char *file_ket_qua = (argc == 7) ? argv[6] : NULL;
    const int D = (int)D_ull;
    const int p = (int)p_ull;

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
    omp_set_num_threads(p);
    double t2 = dong_ho_giay();

    //đào song song
    //biến dùng chung giữa các luồng:
    int found = 0;                         // cờ: đã có luồng tìm thấy chưa (đọc/ghi bằng atomic)
    unsigned long long kq_nonce = 0;       // kết quả, chỉ ghi trong vùng critical
    unsigned char kq_hash[HASH_BYTES];
    unsigned long long lo_ke_tiep = 0;     // dùng cho cách chia theo lô: số thứ tự lô kế tiếp
    unsigned long long tong_lan_thu = 0;   // tổng số lần thử của mọi luồng (reduction)
    int so_luong_thuc = 0;                 // số luồng OpenMP thực sự tạo ra

    #pragma omp parallel reduction(+:tong_lan_thu)
    {
        //biến riêng của từng luồng
        const int t = omp_get_thread_num();
        const int so_luong = omp_get_num_threads();
        char chuoi[BLOCK_INPUT_MAX];       // bộ đệm riêng: các luồng không ghi chung một chỗ
        unsigned char h[HASH_BYTES];
        unsigned long long dem = 0;        // số lần thử của riêng luồng này

        #pragma omp single
        so_luong_thuc = so_luong;

        if (xen_ke) {
            //cách 1: chia xen kẽ
            for (unsigned long long nonce = (unsigned long long)t; nonce < gioi_han;
                 nonce += (unsigned long long)so_luong) {
                if (dem % tham_so == 0) {          // mỗi K lần thử mới đọc cờ một lần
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
                        if (!found) {              // chỉ luồng ĐẦU TIÊN được ghi kết quả
                            kq_nonce = nonce;
                            memcpy(kq_hash, h, HASH_BYTES);
                            #pragma omp atomic write
                            found = 1;
                        }
                    }
                    break;
                }
            }
        } else {
            // ách 2: chia theo lô động
            for (;;) {
                int da_xong;
                #pragma omp atomic read
                da_xong = found;
                if (da_xong) break;

                unsigned long long k;
                #pragma omp atomic capture
                k = lo_ke_tiep++;                  // lấy số thứ tự lô kế tiếp, nguyên tử

                unsigned long long dau = k * tham_so;
                if (dau >= gioi_han || k > gioi_han / tham_so) break;   // hết không gian cho phép
                unsigned long long cuoi = dau + tham_so;
                if (cuoi > gioi_han) cuoi = gioi_han;

                int trung = 0;
                for (unsigned long long nonce = dau; nonce < cuoi; nonce++) {
                    int n = block_input(tien_to, lp, nonce, chuoi, sizeof chuoi);
                    pow_hash(chuoi, n, h);
                    dem++;
                    if (pow_dat_do_kho(h, D)) {
                        #pragma omp critical(ghi_ket_qua)
                        {
                            if (!found) {
                                kq_nonce = nonce;
                                memcpy(kq_hash, h, HASH_BYTES);
                                #pragma omp atomic write
                                found = 1;
                            }
                        }
                        trung = 1;
                        break;
                    }
                }
                if (trung) break;
            }
        }
        tong_lan_thu += dem;
    }   // cuối vùng parallel có barrier ngầm: mọi luồng đã dừng, kết quả đã được ghi xong
    double t3 = dong_ho_giay();

    if (!found) {
        fprintf(stderr, "Khong tim thay nonce trong gioi han %llu - kiem tra lai code\n", gioi_han);
        return 1;
    }

    b.nonce = kq_nonce;
    pow_hex(kq_hash, b.hash);

    // ---- Giai đoạn 4: I/O ra ----
    double t4 = dong_ho_giay();
    if (file_ket_qua != NULL && block_write(file_ket_qua, &b) != 0) return 1;
    double t5 = dong_ho_giay();

    // Tự kiểm chứng (ngoài phần đo giờ).
    if (!pow_xac_minh(&b, D)) {
        fprintf(stderr, "LOI: ket qua khong qua buoc xac minh\n");
        return 1;
    }

    double t_io = (t1 - t0) + (t5 - t4);
    double t_khoi_tao = t2 - t1;
    double t_tinh = t3 - t2;
    double toc_do = (t_tinh > 0) ? (double)tong_lan_thu / t_tinh : 0.0;
    const char *ten_cach = xen_ke ? "xenke" : "lo";

    fprintf(stderr, "[%s, %d luong, tham_so %llu] nonce = %llu, tong so lan thu = %llu\n",
            ten_cach, so_luong_thuc, tham_so, kq_nonce, tong_lan_thu);
    fprintf(stderr, "hash  = %s (%d chu so 0 o dau)\n", b.hash, pow_dem_so_0(kq_hash));
    fprintf(stderr, "Thoi gian tinh = %.6f s, toc do = %.0f hash/s\n", t_tinh, toc_do);

    printf("%s,%s,%d,%d,%llu,%llu,%llu,%.6f,%.6f,%.6f,%.0f,%s\n",
           ten_cach, file_block, D, so_luong_thuc, tham_so, kq_nonce, tong_lan_thu,
           t_io, t_khoi_tao, t_tinh, toc_do, b.hash);
    return 0;
}
