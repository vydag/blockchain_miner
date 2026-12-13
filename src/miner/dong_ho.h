#ifndef DONG_HO_H
#define DONG_HO_H

#include <time.h>

// Trả về thời điểm hiện tại tính bằng giây (số thực). Lấy hiệu hai lần gọi để ra khoảng thời gian.
static inline double dong_ho_giay(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}

#endif
