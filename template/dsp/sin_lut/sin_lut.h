#ifndef __SIN_LUT_H__
#define __SIN_LUT_H__

#include "mbase.h"

/**
 * @brief 查表法计算正弦值
 *
 * @param theta 角度，单位：rad
 * @return Float_t 正弦值，范围 [-1, 1]
 *
 * @note 512 点表 + 线性插值，最大绝对误差约 1.9e-5；输入可以是任意角度，
 *       内部归一化到 [0, 2π)。比 sinf 快，适合每个 PWM 周期都要计算相位的场合。
 */
Float_t Sin_Lut_Get(Float_t theta);

/**
 * @brief 查表法计算正弦值（输入已归一化）
 *
 * @param theta 角度，单位：rad，应大致在 [0, 2π)
 * @return Float_t 正弦值，范围 [-1, 1]
 *
 * @note 省去 fmodf，只做一次回绕，适合内部相位累加器；误差与 Sin_Lut_Get 相同。
 */
Float_t Sin_Lut_Get_Normalized(Float_t theta);

#endif
