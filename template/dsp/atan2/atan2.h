#ifndef __ATAN2_H__
#define __ATAN2_H__

#include "mbase.h"

/**
 * @brief 快速 atan2 近似（单精度）
 *
 * @details 用 atan(a) 五次多项式（|a| <= 1，最大误差约 1.2e-5 rad）加象限还原，
 *          只需一次浮点除法与若干乘加，避免 libm atan2f 的软件超越函数开销。
 *
 * @param y y 分量
 * @param x x 分量
 * @return Float_t 角度，单位：rad，范围 [-pi, pi]；x、y 均为 0 时返回 0
 */
Float_t Atan2_Fast(Float_t y, Float_t x);

#endif
