#ifndef __SOGI_H__
#define __SOGI_H__

#include "mbase.h"

/**
 * @brief 二阶广义积分器（SOGI）正交信号发生器
 *
 * @details 输入 ac_voltage，输出同相分量 alpha 与滞后 90° 的正交分量 beta。
 *          离散化采用 Tustin（双线性变换）：
 *              x = w0 * Ts
 *              y = x^2
 *              temp = 1 / (x + y + 4)
 *              b0 = x * temp, b2 = -b0
 *              a1 = 2*(4 - y) * temp
 *              a2 = (x - y - 4) * temp
 *              qb0 = 0.5*y * temp, qb1 = 2*qb0, qb2 = qb0
 *          差分方程：
 *              osg_u[n]  = b0*(u[n] - u[n-2]) + a1*osg_u[n-1] + a2*osg_u[n-2]
 *              osg_qu[n] = qb0*u[n] + qb1*u[n-1] + qb2*u[n-2]
 *                          + a1*osg_qu[n-1] + a2*osg_qu[n-2]
 */
typedef struct {
    struct {
        Float_t sample_freq;  // 采样频率，单位：Hz
        Float_t grid_freq;    // 中心频率，单位：Hz
    } param;

    struct {
        Float_t b0;
        Float_t b2;
        Float_t a1;
        Float_t a2;
        Float_t qb0;
        Float_t qb1;
        Float_t qb2;

        Float_t u[3];       // 输入历史 [n, n-1, n-2]
        Float_t osg_u[3];   // 同相输出历史 [n, n-1, n-2]
        Float_t osg_qu[3];  // 正交输出历史 [n, n-1, n-2]
    } _state;

    struct {
        Float_t alpha;  // 同相分量，对应 osg_u[0]
        Float_t beta;   // 正交分量，对应 osg_qu[0]
    } out;
} SOGI_t;

/**
 * @brief 初始化 SOGI
 *
 * @param sogi SOGI 结构体指针
 * @param sample_freq 采样（ISR 调用）频率，单位：Hz
 * @param grid_freq 中心频率，单位：Hz
 */
void SOGI_Init(SOGI_t* sogi, Float_t sample_freq, Float_t grid_freq);

/**
 * @brief 复位 SOGI 历史状态与输出
 *
 * @param sogi SOGI 结构体指针
 *
 * @note 系数保留，只清零输入/输出历史与 out。
 */
void SOGI_Reset(SOGI_t* sogi);

/**
 * @brief 设置采样频率
 *
 * @param sogi SOGI 结构体指针
 * @param sample_freq 采样（ISR 调用）频率，单位：Hz
 *
 * @note 自动重算系数，不清历史；需要重新收敛时再调用 SOGI_Reset。
 */
void SOGI_Set_Sample_Frequency(SOGI_t* sogi, Float_t sample_freq);

/**
 * @brief 设置中心频率
 *
 * @param sogi SOGI 结构体指针
 * @param grid_freq 中心频率，单位：Hz
 *
 * @note 自动重算系数，不清历史；需要重新收敛时再调用 SOGI_Reset。
 */
void SOGI_Set_Grid_Frequency(SOGI_t* sogi, Float_t grid_freq);

/**
 * @brief 更新一拍 SOGI
 *
 * @param sogi SOGI 结构体指针
 * @param sample 输入采样值
 *
 * @note 更新后从 out.alpha / out.beta 读取同相与正交分量。
 */
void SOGI_Update(SOGI_t* sogi, Float_t sample);

#endif
