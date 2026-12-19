#include "spll_1ph_sogi.h"
#include "sin_lut.h"

void SPLL_1Ph_SOGI_Init(SPLL_1ph_SOGI_t* analyzer,
                        Float_t grid_freq,
                        Float_t isr_freq,
                        Float_t omega_n,
                        Float_t zeta)
{
    // 保存用户配置参数
    analyzer->param.grid_freq = grid_freq;
    analyzer->param.isr_freq  = isr_freq;
    analyzer->param.omega_n   = omega_n;
    analyzer->param.zeta      = zeta;

    // 初始化 SOGI
    SOGI_Init(&analyzer->_state.sogi, isr_freq, grid_freq);

    // 计算环路滤波器内部系数，并清零历史与输出
    SPLL_1Ph_SOGI_Coeff_Calc(analyzer);
    SPLL_1Ph_SOGI_Reset(analyzer);
}

void SPLL_1Ph_SOGI_Reset(SPLL_1ph_SOGI_t* analyzer)
{
    SOGI_Reset(&analyzer->_state.sogi);

    analyzer->_state.ylf[0]   = 0.0f;
    analyzer->_state.ylf[1]   = 0.0f;
    analyzer->_state.err_prev = 0.0f;

    analyzer->out.fo     = 0.0f;
    analyzer->out.theta  = 0.0f;
    analyzer->out.sine   = 0.0f;
    analyzer->out.cosine = 0.0f;
    analyzer->out.u_Q    = 0.0f;
    analyzer->out.u_D    = 0.0f;
}

void SPLL_1Ph_SOGI_Coeff_Calc(SPLL_1ph_SOGI_t* analyzer)
{
    analyzer->_state.delta_t = 1.0f / analyzer->param.isr_freq;

    // 同步参数并重算 SOGI 系数
    SOGI_Set_Sample_Frequency(&analyzer->_state.sogi, analyzer->param.isr_freq);
    SOGI_Set_Grid_Frequency(&analyzer->_state.sogi, analyzer->param.grid_freq);

    // 环路滤波器整定：二阶系统，误差已按幅值归一化
    // kp = 2*zeta*omega_n/(2*pi)，ki = omega_n^2/(2*pi)
    // 离散形式 Ylf(z) = (b0 + b1*z^-1)/(1 - z^-1)，其中 b0 = kp + ki*Ts，b1 = -kp
    Float_t kp = 2.0f * analyzer->param.zeta * analyzer->param.omega_n / (2.0f * MATH_PI);
    Float_t ki = analyzer->param.omega_n * analyzer->param.omega_n / (2.0f * MATH_PI);

    analyzer->_state.lpf_b0 = kp + ki * analyzer->_state.delta_t;
    analyzer->_state.lpf_b1 = -kp;
}

void SPLL_1Ph_SOGI_Update(SPLL_1ph_SOGI_t* analyzer, Float_t ac_voltage)
{
    // 步骤 1-2：SOGI 正交信号发生器
    SOGI_Update(&analyzer->_state.sogi, ac_voltage);

    Float_t alpha = analyzer->_state.sogi.out.alpha;
    Float_t beta  = analyzer->_state.sogi.out.beta;

    // -------------------------------------------------------------------------
    // 步骤 3：Park 变换（αβ → dq）
    // -------------------------------------------------------------------------
    // 将 SOGI 生成的正交信号 (osg_u, osg_qu) 视为 αβ 坐标系下的分量
    // 通过 Park 变换投影到旋转的 dq 坐标系上
    // 当锁相环锁定时，Q 轴分量 u_Q 应趋近于 0

    analyzer->out.u_Q = analyzer->out.cosine * alpha + analyzer->out.sine * beta;
    analyzer->out.u_D = analyzer->out.cosine * beta - analyzer->out.sine * alpha;

    // -------------------------------------------------------------------------
    // 步骤 4：归一化相位误差
    // -------------------------------------------------------------------------
    // u_Q = A*sin(θ-θref)，u_D = -A*cos(θ-θref)
    // err = u_Q / sqrt(u_Q^2 + u_D^2) = sin(θ-θref)，与输入幅值无关

    Float_t mag = sqrtf(analyzer->out.u_Q * analyzer->out.u_Q
                      + analyzer->out.u_D * analyzer->out.u_D);
    Float_t err = (mag > 1e-6f) ? (analyzer->out.u_Q / mag) : 0.0f;

    // -------------------------------------------------------------------------
    // 步骤 5：环路滤波器（PI 型）
    // -------------------------------------------------------------------------
    // 传递函数：Ylf(z) = (b0 + b1*z^-1) / (1 - z^-1)
    // b0 = kp + ki*Ts，b1 = -kp，err 已归一化

    analyzer->_state.ylf[0] = analyzer->_state.ylf[1]
                        + analyzer->_state.lpf_b0 * err
                        + analyzer->_state.lpf_b1 * analyzer->_state.err_prev;

    // 更新环路滤波器历史值
    analyzer->_state.ylf[1]   = analyzer->_state.ylf[0];
    analyzer->_state.err_prev = err;

    // -------------------------------------------------------------------------
    // 步骤 6：VCO 压控振荡器
    // -------------------------------------------------------------------------
    // 将环路滤波器输出叠加到额定频率上，得到实际输出频率
    // 对频率积分得到相位角，并计算对应的正弦和余弦值

    // 输出频率 = 额定频率 + 频率修正量
    analyzer->out.fo = analyzer->param.grid_freq + analyzer->_state.ylf[0];

    // 相位角积分：θ[n] = θ[n-1] + 2π * fo * Ts
    analyzer->out.theta += analyzer->out.fo * analyzer->_state.delta_t * 2.0f * MATH_PI;

    // 相位角限幅：保持在 [0, 2π) 范围内
    if (analyzer->out.theta >= 2.0f * MATH_PI) {
        analyzer->out.theta -= 2.0f * MATH_PI;
    }

    // 计算相位角的正弦和余弦值，供下一次 Park 变换使用
    Float_t theta_cos = analyzer->out.theta + 0.5f * MATH_PI;
    if (theta_cos >= 2.0f * MATH_PI) {
        theta_cos -= 2.0f * MATH_PI;
    }

    analyzer->out.sine   = Sin_Lut_Get(analyzer->out.theta);
    analyzer->out.cosine = Sin_Lut_Get(theta_cos);
}
