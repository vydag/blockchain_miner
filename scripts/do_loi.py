# do_loi.py: đo tốc độ băm khi ghim tiến trình vào từng luồng logic
# chạy bằng Python của Windows (PowerShell), không chạy trong WSL:
#   python do_loi.py
import ctypes
import hashlib
import os
import statistics as st
import time
from multiprocessing import Barrier, Process, Queue

SO_LAN_BAM = 2_000_000
LAP = 3


def ghim(cpu):
    if os.name == "nt":
        k = ctypes.windll.kernel32
        k.GetCurrentProcess.restype = ctypes.c_void_p
        k.SetProcessAffinityMask.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
        if not k.SetProcessAffinityMask(k.GetCurrentProcess(), 1 << cpu):
            raise OSError(f"không ghim được vào luồng {cpu}")
    else:
        os.sched_setaffinity(0, {cpu})


def lam(cpu, rao, q):
    ghim(cpu)
    du_lieu = b"x" * 100
    rao.wait()   # chờ đủ tiến trình rồi mới bấm giờ
    t = time.perf_counter()
    for _ in range(SO_LAN_BAM):
        hashlib.sha256(du_lieu).digest()
    q.put(SO_LAN_BAM / (time.perf_counter() - t))


def do(cpus):
    kq = []
    for _ in range(LAP):
        rao, q = Barrier(len(cpus)), Queue()
        ds = [Process(target=lam, args=(c, rao, q)) for c in cpus]
        for p in ds:
            p.start()
        kq.append(sum(q.get() for _ in ds))
        for p in ds:
            p.join()
    return st.median(kq) / 1e6


if __name__ == "__main__":
    n = os.cpu_count()
    print("Từng luồng một (triệu hash/s)")
    for c in range(n):
        print(f"  luồng {c:2d}: {do([c]):.2f}")
    print("Cặp luồng 0 và j (tổng, triệu hash/s)")
    for j in range(1, n):
        print(f"  (0,{j:2d}): {do([0, j]):.2f}")
