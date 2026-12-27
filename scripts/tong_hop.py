# tong_hop.py: gộp kết quả thô thành bảng (trung vị, min-max, độ lệch chuẩn,
# speedup, hiệu suất) và vẽ biểu đồ.
#
# Chạy từ thư mục gốc của repo:
#   python3 scripts/tong_hop.py
#   python3 scripts/tong_hop.py duong_dan/file.csv            # dùng file khác
#   python3 scripts/tong_hop.py duong_dan/file.csv thu_muc    # và ghi kết quả vào thu_muc
#
# Đầu vào: results/raw/thuc_nghiem.csv (do scripts/run_experiments.sh tạo)
# Đầu ra (trong results/ hoặc thư mục đã chọn):
#   summary/tong_hop.csv, mỗi cấu hình một dòng
#   figures/speedup_hieu_suat.png
#   figures/anh_huong_K_C.png
#   figures/lam_thua.png


import csv
import os
import statistics as st
import sys
from collections import defaultdict

import matplotlib
matplotlib.use("Agg")   # chỉ vẽ ra file, không mở cửa sổ
import matplotlib.pyplot as plt

VAO = sys.argv[1] if len(sys.argv) > 1 else "results/raw/thuc_nghiem.csv"
RA = sys.argv[2] if len(sys.argv) > 2 else "results"
THU_MUC_BANG = os.path.join(RA, "summary")
THU_MUC_HINH = os.path.join(RA, "figures")

# mỗi cách chia dùng một màu cố định ở mọi biểu đồ
MAU_XENKE = "#257de0"     # xen kẽ: xanh dương
MAU_LO = "#f47230"        # lô động: cam
MAU_CHU = "#191919"
MAU_CHU_PHU = "#666666"
MAU_LUOI = "#e3e3e3"
MAU_LY_TUONG = "#9c9c9c"

plt.rcParams.update({
    "font.family": "DejaVu Sans",   # font có đủ dấu tiếng Việt
    "font.size": 10,
    "axes.edgecolor": MAU_CHU_PHU,
    "axes.labelcolor": MAU_CHU,
    "xtick.color": MAU_CHU_PHU,
    "ytick.color": MAU_CHU_PHU,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "axes.grid": True,
    "grid.color": MAU_LUOI,
    "grid.linewidth": 0.8,
    "axes.axisbelow": True,
})


def doc_ket_qua(duong_dan):
    # đọc CSV thô, đổi các cột số sang kiểu số
    ds = []
    with open(duong_dan, encoding="utf-8") as f:
        for r in csv.DictReader(f):
            if not r.get("nhom"):
                continue
            ds.append({
                "nhom": r["nhom"], "lan": int(r["lan_chay"]), "che_do": r["che_do"],
                "D": int(r["D"]), "p": int(r["so_luong"]), "tham_so": r["tham_so"],
                "nonce": int(r["nonce"]), "so_lan_thu": int(r["so_lan_thu"]),
                "t_io": float(r["t_io_s"]), "t_kt": float(r["t_khoi_tao_s"]),
                "t_tinh": float(r["t_tinh_s"]), "toc_do": float(r["toc_do_hash_s"]),
            })
    return ds


def tong_hop(ds):
    # gom các lần chạy của cùng một cấu hình rồi tính thống kê
    nhom = defaultdict(list)
    for r in ds:
        nhom[(r["nhom"], r["che_do"], r["D"], r["p"], r["tham_so"])].append(r)

    # mốc so sánh: trung vị t_tinh của bản tuần tự, theo từng D
    co_so = {k[2]: st.median(x["t_tinh"] for x in v)
             for k, v in nhom.items() if k[0] == "A"}

    bang = []
    for (ng, cd, D, p, ts), v in sorted(nhom.items(),
                                        key=lambda kv: (kv[0][0], kv[0][2], kv[0][1],
                                                        int(kv[0][4]), kv[0][3])):
        t = [x["t_tinh"] for x in v]
        t_med = st.median(t)
        # nếu file không có dòng tuần tự cùng D thì không tính được speedup
        goc = co_so.get(D)
        s = goc / t_med if goc else float("nan")
        thua = [x["so_lan_thu"] - (x["nonce"] + 1) for x in v]
        bang.append({
            "nhom": ng, "che_do": cd, "D": D, "so_luong": p, "tham_so": ts, "so_lan_chay": len(v),
            "t_tinh_median": t_med, "t_tinh_min": min(t), "t_tinh_max": max(t),
            "t_tinh_stdev": st.stdev(t) if len(t) > 1 else 0.0,
            "t_io_median": st.median(x["t_io"] for x in v),
            "t_khoi_tao_median": st.median(x["t_kt"] for x in v),
            "toc_do_median": st.median(x["toc_do"] for x in v),
            "speedup": s,
            "speedup_min": goc / max(t) if goc else float("nan"),
            "speedup_max": goc / min(t) if goc else float("nan"),
            "hieu_suat": s / p,
            "lan_thu_thua_median": st.median(thua),
        })
    return bang, nhom, co_so


def ghi_bang(bang):
    os.makedirs(THU_MUC_BANG, exist_ok=True)
    duong_dan = os.path.join(THU_MUC_BANG, "tong_hop.csv")
    cot = list(bang[0].keys())
    with open(duong_dan, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=cot)
        w.writeheader()
        for d in bang:
            w.writerow({k: (f"{v:.6g}" if isinstance(v, float) else v) for k, v in d.items()})
    print("Đã ghi", duong_dan)


def ve_speedup_hieu_suat(bang):
    # hàng trên là speedup, hàng dưới là hiệu suất, mỗi cột một giá trị D
    ds_D = sorted({d["D"] for d in bang if d["nhom"] == "B"})
    if not ds_D:
        return   # không có nhóm B thì bỏ qua hình này
    fig, truc = plt.subplots(2, len(ds_D), figsize=(4.2 * len(ds_D), 7.0),
                             sharex=True, squeeze=False)
    kieu = {"xenke": (MAU_XENKE, "o", "Xen kẽ (xenke)"), "lo": (MAU_LO, "s", "Lô động (lo)")}
    p_max = max(d["so_luong"] for d in bang if d["nhom"] == "B")
    for j, D in enumerate(ds_D):
        ax_s, ax_e = truc[0][j], truc[1][j]
        ax_s.plot([1, p_max], [1, p_max], "--", color=MAU_LY_TUONG, lw=1.5, label="Lý tưởng")
        ax_e.axhline(100, ls="--", color=MAU_LY_TUONG, lw=1.5)
        for cd, (mau, mk, ten) in kieu.items():
            dong = sorted([d for d in bang if d["nhom"] == "B" and d["che_do"] == cd and d["D"] == D],
                          key=lambda d: d["so_luong"])
            x = [d["so_luong"] for d in dong]
            s = [d["speedup"] for d in dong]
            sai_duoi = [d["speedup"] - d["speedup_min"] for d in dong]
            sai_tren = [d["speedup_max"] - d["speedup"] for d in dong]
            ax_s.errorbar(x, s, yerr=[sai_duoi, sai_tren], color=mau, marker=mk, ms=7, lw=2,
                          capsize=3, elinewidth=1, label=ten)
            ax_e.plot(x, [d["hieu_suat"] * 100 for d in dong], color=mau, marker=mk, ms=7, lw=2)
        ax_s.set_title(f"D = {D}", color=MAU_CHU, fontsize=12, loc="left")
        ax_s.set_ylim(0, p_max + 1)
        ax_e.set_ylim(0, 115)
        ax_e.set_xlabel("Số luồng")
        ax_e.set_xticks([1, 2, 4, 8, 12, 16])
        if j == 0:
            ax_s.set_ylabel("Speedup (lần)")
            ax_e.set_ylabel("Hiệu suất (%)")
    h, l = truc[0][0].get_legend_handles_labels()
    fig.legend(h, l, loc="upper center", ncol=3, frameon=False, bbox_to_anchor=(0.5, 1.0))
    fig.text(0.5, 0.005, "Điểm là median của các lần chạy; thanh sai số là min–max. "
             "Đường cơ sở: bản tuần tự cùng D.", ha="center", color=MAU_CHU_PHU, fontsize=9)
    fig.tight_layout(rect=(0, 0.02, 1, 0.95))
    duong_dan = os.path.join(THU_MUC_HINH, "speedup_hieu_suat.png")
    fig.savefig(duong_dan, dpi=160, facecolor="white")
    plt.close(fig)
    print("Đã vẽ", duong_dan)


def ve_anh_huong_K_C(bang):
    # ảnh hưởng của K (xenke) và C (lo) khi D và số luồng cố định (nhóm C)
    dong_c = [d for d in bang if d["nhom"] == "C"]
    if not dong_c:
        return
    D = dong_c[0]["D"]
    p = dong_c[0]["so_luong"]
    fig, truc = plt.subplots(1, 2, figsize=(9.5, 4.2), sharey=True)
    cau_hinh = [("xenke", MAU_XENKE, "o", "K (đọc cờ found sau mỗi K lần thử)"),
                ("lo", MAU_LO, "s", "C (số nonce mỗi lô)")]
    for ax, (cd, mau, mk, nhan_x) in zip(truc, cau_hinh):
        dong = sorted([d for d in dong_c if d["che_do"] == cd], key=lambda d: int(d["tham_so"]))
        x = [int(d["tham_so"]) for d in dong]
        y = [d["t_tinh_median"] for d in dong]
        ax.errorbar(x, y, yerr=[[a - d["t_tinh_min"] for a, d in zip(y, dong)],
                                [d["t_tinh_max"] - a for a, d in zip(y, dong)]],
                    color=mau, marker=mk, ms=7, lw=2, capsize=3, elinewidth=1)
        ax.set_xscale("log")
        ax.set_xlabel(nhan_x)
        ax.set_ylim(0, max(d["t_tinh_max"] for d in dong_c) * 1.2)
        ax.set_title("Xen kẽ (xenke)" if cd == "xenke" else "Lô động (lo)",
                     color=MAU_CHU, fontsize=12, loc="left")
    truc[0].set_ylabel("Thời gian tính (s)")
    fig.text(0.5, 0.005, f"D = {D}, {p} luồng. Điểm là median; thanh sai số là min–max.",
             ha="center", color=MAU_CHU_PHU, fontsize=9)
    fig.tight_layout(rect=(0, 0.03, 1, 1))
    duong_dan = os.path.join(THU_MUC_HINH, "anh_huong_K_C.png")
    fig.savefig(duong_dan, dpi=160, facecolor="white")
    plt.close(fig)
    print("Đã vẽ", duong_dan)


def ve_lam_thua(nhom):
    # số lần thử vượt quá nonce+1 ở D lớn nhất, mỗi chấm là một lần chạy
    if not any(k[0] == "B" for k in nhom):
        return   # không có nhóm B thì bỏ qua hình này
    D = max(k[2] for k in nhom if k[0] == "B")
    ds_p = sorted({k[3] for k in nhom if k[0] == "B" and k[2] == D and k[3] > 1})
    ts = {"xenke": "1000", "lo": "10000"}
    fig, ax = plt.subplots(figsize=(8, 4.6))
    ax.axhline(0, color=MAU_LY_TUONG, lw=1.2, ls="--")
    for cd, mau, mk, lech, ten in (("xenke", MAU_XENKE, "o", -0.17, "Xen kẽ (xenke, K=1000)"),
                                   ("lo", MAU_LO, "s", 0.17, "Lô động (lo, C=10000)")):
        for i, p in enumerate(ds_p):
            v = nhom[("B", cd, D, p, ts[cd])]
            y = [(x["so_lan_thu"] - (x["nonce"] + 1)) / 1e6 for x in v]
            ax.plot([i + lech] * len(y), y, mk, color=mau, ms=7, alpha=0.9,
                    label=ten if i == 0 else None)
            ax.plot([i + lech - 0.08, i + lech + 0.08], [st.median(y)] * 2, color=MAU_CHU, lw=2)
    ax.set_xticks(range(len(ds_p)))
    ax.set_xticklabels(ds_p)
    ax.set_xlabel("Số luồng")
    ax.set_ylabel("Số lần thử thừa so với tuần tự (triệu)")
    ax.legend(frameon=False, loc="upper left")
    fig.text(0.5, 0.005, f"D = {D}. Mỗi chấm là một lần chạy, vạch đen là median. "
             "Âm nghĩa là luồng thắng đi trước các luồng khác.",
             ha="center", color=MAU_CHU_PHU, fontsize=9)
    fig.tight_layout(rect=(0, 0.03, 1, 1))
    duong_dan = os.path.join(THU_MUC_HINH, "lam_thua.png")
    fig.savefig(duong_dan, dpi=160, facecolor="white")
    plt.close(fig)
    print("Đã vẽ", duong_dan)


def main():
    ds = doc_ket_qua(VAO)
    print(f"Đọc {len(ds)} dòng từ {VAO}")
    bang, nhom, _ = tong_hop(ds)
    os.makedirs(THU_MUC_HINH, exist_ok=True)
    ghi_bang(bang)
    ve_speedup_hieu_suat(bang)
    ve_anh_huong_K_C(bang)
    ve_lam_thua(nhom)


if __name__ == "__main__":
    main()