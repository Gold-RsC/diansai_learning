# template API 速查

浮点类型统一用 `Float_t`（`mbase.h` 中 `typedef float Float_t;`）。
函数命名统一为 `Xxx_Yyy_Init` / `Xxx_Yyy_Update`，类型名 `Xxx_Yyy_t`。

目录按功能与信号域分组：

```
mbase/          基础类型与宏
driver/         MCU 外设驱动（依赖具体芯片的 HAL）
dsp/            通用 DSP 原语（与具体电路无关）
filter/         通用滤波器
control/
  common/       与拓扑无关的控制原语
  dc/           直流量场合（DC-DC 及其衍生）
  ac/           交流量场合（逆变、并网、并联）
measure/
  dc/           直流量测量
  ac/           交流量测量
debug/          调试输出与上位机
```

## 目录

**mbase** — 基础类型与宏

- [mbase](#mbase)

**driver/** — MCU 外设驱动

- [driver/hrtim](#driverhrtim)
- [driver/adc](#driveradc)

**dsp/** — 通用 DSP 原语

- [dsp/atan2](#dspatan2)
- [dsp/notch](#dspnotch)
- [dsp/goertzel](#dspgoertzel)
- [dsp/lpf](#dsplpf)
- [dsp/sin_lut](#dspsin_lut)
- [dsp/sogi](#dspsogi)

**filter/** — 通用滤波器

- [filter/harmonic](#filterharmonic)
- [filter/kalman](#filterkalman)
- [filter/sliding](#filtersliding)

**control/common/** — 与拓扑无关的控制原语

- [control/common/pid](#controlcommonpid)
- [control/common/soft_start](#controlcommonsoft_start)
- [control/common/protect](#controlcommonprotect)

**control/dc/** — 直流量场合

- [control/dc/dcdc](#controldcdcdc)
- [control/dc/cv_cc](#controldccv_cc)
- [control/dc/mppt](#controldcmppt)

**control/ac/** — 交流量场合

- [control/ac/qpr](#controlacqpr)
- [control/ac/droop](#controlacdroop)
- [control/ac/spwm](#controlacspwm)

**measure/dc/** — 直流量测量

- [measure/dc/dc_meter](#measuredcdc_meter)

**measure/ac/** — 交流量测量

- [measure/ac/sin_analyzer](#measureacsin_analyzer)
- [measure/ac/spll](#measureacspll)
- [measure/ac/thd](#measureacthd)

**debug/** — 调试输出与上位机

- [debug/print_adapt](#debugprint_adapt)
- [debug/vofa](#debugvofa)
- [debug/debug](#debugdebug)

## mbase

无函数，只有类型与宏，所有模块的根依赖。

```c
Float_t             等价于 float
MATH_PI             3.1415926f
MATH_2PI            (2.0f * MATH_PI)
GRID_FREQUENCY      50.0f

min(x, y)           (x) < (y) ? (x) : (y)
max(x, y)           (x) > (y) ? (x) : (y)
clamp(x, min, max)  限幅
diff(x, y)          fabsf((x) - (y))
```

## driver/hrtim

HRTIM 高分辨率 PWM 的 CubeMX 配置封装。句柄、周期、死区、输出极性、驱动源
都在 CubeMX 里配；本模块只做运行期的启停、中断使能、比较值写入，
并把 HAL 的 16 个 `__weak` 回调集中成一张注册表。

```c
#define HRTIM_HANDLER (&hhrtim1)   // 指向 CubeMX 生成的句柄，名字不符时改这一行

/* 启停。参数可用 "|" 拼接 */
CHRTIM_Timer_Start(hrtim_timerid);               // 参数用 HRTIM_TIMERID_*
CHRTIM_Output_Start(hrtim_output_identifier);    // 参数用 HRTIM_OUTPUT_Tx1 / Tx2

/* 中断使能 */
CHRTIM_Master_Enable_IT(hrtim_master_interrupt_register);
CHRTIM_Master_Disable_IT(hrtim_master_interrupt_register);
CHRTIM_Timer_Enable_IT(hrtim_timer_index, hrtim_timer_interrupt_register);
CHRTIM_Timer_Disable_IT(hrtim_timer_index, hrtim_timer_interrupt_register);

/* 改占空比：cmp_value = 周期 × 占空比 */
CHRTIM_Compare_Set(hrtim_timer_index, cmp_unit, cmp_value);

/* 回调注册 */
void CHRTIM_IT_Callbacks_Register(HRTIM_IT_Callbacks_t* hrtim_it_callbacks);
```

`HRTIM_IT_Callbacks_t` 共 16 个成员：`registers_update_cbk`、`repetition_event_cbk`、
`compare1~4_cbk`、`capture1~2_cbk`、`delayed_protection_cbk`、`counter_reset_cbk`、
`output1_set_cbk`、`output1_reset_cbk`、`output2_set_cbk`、`output2_reset_cbk`、
`burst_dma_transfer_cbk`、`error_cbk`。未注册的成员会被判空跳过。

`error_cbk` 收到的 `TimerIdx` 恒为 `HRTIM_TIMERINDEX_NUM`（= 7），**不是有效的
定时器索引**，不要拿它去索引数组。这一点在 `config_hrtim.h` 的成员注释里也写了。

**CubeMX 侧该配哪些项（时钟、周期、预装载、死区、置位/复位源）写在
`config_hrtim.h` 顶部的注释里。**

## driver/adc

多通道 ADC 的 CubeMX 配置封装：定时器触发 + DMA 循环搬运 + 回调注册。
VREFINT 走**注入组**测 VDDA，规则组只搬模拟通道。

```c
/* 用户配置区 */
#define ADC1_CHANNEL_NUM 2     // 只统计规则组模拟通道，必须与 CubeMX 的 Number of Conversion 一致
#define ADC2_CHANNEL_NUM 0
...
typedef uint16_t ADC_DMA_Buffer_t;   // 与 CubeMX 里 DMA 数据宽度对应

/* 共享缓冲，各 ADC 依次排布 */
#define ADC_DMA_BUFFER_SIZE (...)
extern volatile ADC_DMA_Buffer_t adc_dma_buffer[ADC_DMA_BUFFER_SIZE];

#define ADC_DMA1_BUFFER_OFFSET (0)
#define ADC_DMA2_BUFFER_OFFSET (ADC_DMA1_BUFFER_OFFSET + ADC1_CHANNEL_NUM)
...

/* 句柄 */
#define ADC1_HANDLER (&hadc1)
...
#define ADC_USE_INJECTED_VREFINT 1
#define ADC_VREFINT_HANDLER      ADC1_HANDLER

void CADC_Start(void);
void CADC_Stop(void);

void ADC_IT_Callbacks_Register(ADC_IT_Callbacks_t* adc_it_callbacks);

/* VDDA 实测校准：用注入组的 VREFINT 反推实际 VDDA，不依赖 3.3V 标称值 */
extern volatile Float_t VDDA_mv;
extern volatile Float_t adc_calibrated_mv[ADC_DMA_BUFFER_SIZE];
```

`ADC_IT_Callbacks_t` 两个成员：`regular_conv_cplt_cbk`、`injected_conv_cplt_cbk`，
未注册会被判空跳过。`adc_calibrated_mv[i]` 与规则组 `adc_dma_buffer[i]`
一一对应，VDDA 单独放在 `VDDA_mv`。

`CADC_Start` 完成校准、启动规则组 DMA，再启动注入组。注入组完成前
`VDDA_mv == 0`，校准会跳过，`adc_calibrated_mv` 保持 0。

**CubeMX 侧：VREFINT 配在注入组 Rank 1（采样时间给足，如 640.5 cycles），
规则组只放模拟通道；连续转换要关掉、规则组触发源选 HRTIM 的 ADC 触发 1，
注入组选 ADC 触发 2。具体配置项注释在 `config_adc.h` 顶部。**

## 说明：两个 config 头依赖尚未创建的文件

`config_hrtim.h` include 了 `"hrtim.h"`，`config_adc.h` include 了 `"adc.h"` 与 `"stm32g474xx.h"`。
**这些文件不在仓库里**，仓库里单独编译会停在
`fatal error: hrtim.h: No such file or directory`。

## dsp/sogi

二阶广义积分器（SOGI）正交信号发生器：输入采样值，输出同相分量 `alpha` 与滞后 90° 的正交分量 `beta`。

```c
void SOGI_Init(SOGI_t* sogi, Float_t sample_freq, Float_t grid_freq);
void SOGI_Reset(SOGI_t* sogi);
void SOGI_Set_Sample_Frequency(SOGI_t* sogi, Float_t sample_freq);
void SOGI_Set_Grid_Frequency(SOGI_t* sogi, Float_t grid_freq);
void SOGI_Update(SOGI_t* sogi, Float_t sample);
```

结果在 `out.alpha` / `out.beta`。`SPLL`、`sin_analyzer`、`power_meter` 共用该模块。

`SOGI_Init` 内部已完成系数计算与复位；系数计算为模块内部实现，外部通过 `SOGI_Init` 或两个 Setter 触发重算。运行中改采样频率或中心频率直接调用两个 Setter，会自动重算系数，不清历史状态，需要重新收敛时再调用 `SOGI_Reset`。

## dsp/atan2

快速 `atan2` 近似：把 `|y|/|x|` 归一化后用五次多项式算 `atan`，再按象限还原。
只需 1 次浮点除法与若干乘加，避免 libm `atan2f` 的软件超越函数开销，最大误差约 `1.2e-5 rad`。

```c
Float_t Atan2_Fast(Float_t y, Float_t x);
```

返回角度单位 rad，范围 `[-π, π]`；`x`、`y` 均为 0 时返回 0。`sin_analyzer` 与 `goertzel` 用它计算相位。

## dsp/notch

二阶 IIR 陷波器。中心频率处增益**严格为 0**，直流与奈奎斯特频率处严格为 1。

```c
void    Notch_Filter_Init(Notch_Filter_t* filter,
                          Float_t freq,          // 陷波中心频率，Hz
                          Float_t sample_freq,   // 采样频率，Hz
                          Float_t q,             // 品质因数，建议 20 ~ 50
                          Float_t initial_value);
Float_t Notch_Filter_Update(Notch_Filter_t* filter, Float_t input);
```

## dsp/goertzel

单频点 DFT。O(N) 单次遍历，无 twiddle 表，无需存储采样数组。
每满 `window_size` 点输出一次幅值与相位。

```c
void    Goertzel_Init(Goertzel_t* goertzel,
                      Float_t sample_freq, Float_t target_freq, uint32_t window_size);
void    Goertzel_Reset(Goertzel_t* goertzel);
Float_t Goertzel_Update(Goertzel_t* goertzel, Float_t sample);
```

结果在 `out.magnitude` / `out.phase`，`out.ready` 为单拍脉冲。相位由 `Atan2_Fast`（`dsp/atan2`）计算。

**窗口必须取基波的整数个周期**，否则频谱泄漏。

## dsp/lpf

一阶 IIR 低通。直流增益严格为 1，-3dB 点位于 `cutoff_freq`。

```c
void    Lpf_Filter_Init(Lpf_Filter_t* lpf,
                        Float_t sample_freq, Float_t cutoff_freq,
                        Float_t out_min, Float_t out_max, Float_t initial_value);
Float_t Lpf_Filter_Update(Lpf_Filter_t* lpf, Float_t input);
```

## dsp/sin_lut

查表法正弦：512 点表 + 线性插值，输入任意角度（rad），输出 `[-1, 1]`。
最大绝对误差约 `1.9e-5`，支持至少 400 点/周期，比 `sinf` 快，适合每个 PWM 周期都要计算相位的场合。

```c
Float_t Sin_Lut_Get(Float_t theta);
```

表在 flash 中（1 KB），无初始化与内部状态，可直接替换 `sinf`。

## filter/harmonic

2、3、5 次谐波抑制，三个陷波器**级联**。`gain_h` 为抑制强度（0 直通，1 完全滤除）。

```c
void    Harmonic_Filter_Init(Harmonic_Filter_t* filter,
                             Float_t gain_2, Float_t gain_3, Float_t gain_5,
                             Float_t sample_freq, Float_t grid_freq,
                             Float_t out_min, Float_t out_max, Float_t initial_value);
Float_t Harmonic_Filter_Update(Harmonic_Filter_t* filter, Float_t measurement);
```

## filter/kalman

一维 Kalman 滤波器。

```c
void    Kalman_Filter_Init(Kalman_Filter_t* filter, Float_t Q, Float_t R,
                           Float_t out_min, Float_t out_max, Float_t initial_value);
Float_t Kalman_Filter_Update(Kalman_Filter_t* filter, Float_t measurement);
```

## filter/sliding

滑动平均，窗口 5 点（`SLIDING_FILTER_WINDOW_SIZE`）。

```c
void    Sliding_Filter_Init(Sliding_Filter_t* filter,
                            Float_t out_min, Float_t out_max, Float_t initial_value);
Float_t Sliding_Filter_Update(Sliding_Filter_t* filter, Float_t measurement);
```

## control/common/pid

P / PI / PD / PID 控制器族。P 是位置式，PI/PD/PID 是增量式；增量式的状态就是
被限幅的输出，**本身不会积分饱和**。PD/PID 的 D 项用误差（或测量值）的二阶差分，
不除以 `dt`；前两拍 D 为 0。

```c
void    P_Init(P_t* controller, Float_t kp, Float_t out_min, Float_t out_max,
               Float_t init_value);
Float_t P_Update(P_t* controller, Float_t now, Float_t target);
void    P_Reset(P_t* controller, Float_t init_value);

void    PI_Init(PI_t* controller, Float_t kp, Float_t ki, Float_t out_min, Float_t out_max,
                Float_t init_value);
Float_t PI_Update(PI_t* controller, Float_t now, Float_t target);
void    PI_Reset(PI_t* controller, Float_t init_value);
void    PI_Set_Output(PI_t* controller, Float_t output);

void    PD_Init(PD_t* controller, Float_t kp, Float_t kd,
                Float_t out_min, Float_t out_max, Float_t init_value);
Float_t PD_Update(PD_t* controller, Float_t now, Float_t target);
void    PD_Reset(PD_t* controller, Float_t init_value);
void    PD_Set_Output(PD_t* controller, Float_t output);

void    PID_Init(PID_t* controller, Float_t kp, Float_t ki, Float_t kd,
                 Float_t out_min, Float_t out_max, Float_t init_value);
Float_t PID_Update(PID_t* controller, Float_t now, Float_t target);
void    PID_Reset(PID_t* controller, Float_t init_value);
void    PID_Set_Output(PID_t* controller, Float_t output);
```

- P：`out = clamp(kp * (target - now), ...)`，无内部状态；
- PI：`Δu = kp·Δe + ki·e`；
- PD：`Δu = kp·Δe + kd·(e[n] - 2e[n-1] + e[n-2])`，D 只对误差做二阶差分；
- PID：`Δu = kp·Δe + ki·e + kd·D`，D 对误差 `e` 做二阶差分。

`kd` 是离散二阶差分增益，已经把采样周期吸收进去；采样率改变时需要重新整定。
`ki` 仍按每次 Update 累加、不乘 `dt`。`init_value` 是输出初值，也是 `Reset` 的复位值。
增量式的 `out` 从 0 起会有一段爬升过程；有前馈时把工作点直接传给输出，可以省掉这段暂态。

simulation 里的实现用 `de/dt` 再乘 `kd`，并带 `tf` 一阶低通，还支持对测量值微分；
本模板按离散二阶差分实现，不使用 `dt` 和 `tf`，D 固定对误差，所以两者的 `kd` 数值不能直接照搬。
simulation 的可选前馈输入也暂未加入，本模板保持与原 PI 一样的两输入接口。

## control/common/soft_start

软启动斜坡限制器。上下行都受限，兼作变化率限制器。

```c
void    Soft_Start_Init(Soft_Start_t* controller, Float_t step, Float_t start);
void    Soft_Start_Reset(Soft_Start_t* controller);
Float_t Soft_Start_Update(Soft_Start_t* controller, Float_t target);
```

## control/common/protect

过压/过流与欠压保护。带回差、计数去抖、跳闸锁存。

```c
void Protect_Init(Protect_t* controller, Float_t over_threshold, Float_t under_threshold,
                  Float_t hysteresis, uint16_t trip_count);
void Protect_Reset(Protect_t* controller);
void Protect_Update(Protect_t* controller, Float_t value);
```

结果在 `out.over` / `out.under` / `out.tripped`。
`tripped` 为锁存位，须 `Protect_Reset` 才能清除。

## control/dc/dcdc

DC-DC 拓扑模型。**不含控制环路**，只提供稳态关系、前馈占空比、增益与安全区。

```c
typedef enum { DCDC_BUCK, DCDC_BOOST, DCDC_BUCK_BOOST } Dcdc_Topology_t;

void    Dcdc_Init(Dcdc_t* controller, Dcdc_Topology_t topology);
Float_t Dcdc_Feedforward(Dcdc_t* controller, Float_t v_in, Float_t v_target);
Float_t Dcdc_Clamp_Duty(Dcdc_t* controller, Float_t duty);
Float_t Dcdc_Plant_Gain(Dcdc_t* controller, Float_t v_in, Float_t duty);
```

Boost 与 Buck-Boost 有右半平面零点，闭环带宽不要超过开关频率的 1/10。

## control/dc/cv_cc

CV/CC 双环控制器。两环同时运行，带切换回差；闲置环跟踪生效环，
切换瞬间占空比不跳变。

```c
typedef enum { CV_CC_MODE_CV, CV_CC_MODE_CC } CV_CC_Mode_t;

void    CV_CC_Init(CV_CC_t* controller, Float_t kp_v, Float_t ki_v,
                   Float_t kp_i, Float_t ki_i, Float_t switch_margin,
                   Float_t out_min, Float_t out_max, Float_t init_value);
void    CV_CC_Reset(CV_CC_t* controller, Float_t init_value);
Float_t CV_CC_Update(CV_CC_t* controller, Float_t v_out, Float_t i_out,
                     Float_t v_target, Float_t i_target);
```

**目标值是 `Update` 的入参，不在 `param` 里**——所以运行中可以随时改充电电压/限流值，
不必重新 `Init`。当前模式读 `controller->_state.mode`。

## control/dc/mppt

扰动观察法 MPPT。功率上升则保持扰动方向，下降则反向。

```c
void    MPPT_Init(MPPT_t* controller, Float_t step, Float_t min_duty, Float_t max_duty,
                  uint32_t period);
void    MPPT_Reset(MPPT_t* controller);
Float_t MPPT_Update(MPPT_t* controller, Float_t v_in, Float_t i_in);
```

输入电压/电流应先经低通滤波，否则功率比较会被噪声翻转。

## control/ac/qpr

准比例谐振（QPR）控制器。`G(s) = kp + 2*kr*wc*s/(s^2 + 2*wc*s + w0^2)`，谐振频率处
增益为 `kp + kr`，直流增益为 `kp`。用于交流量闭环——PI 对交流量有稳态误差，QPR 没有。

```c
void    QPR_Init(QPR_t* controller, Float_t kp, Float_t kr,
                Float_t resonant_freq, Float_t bandwidth, Float_t sample_freq,
                Float_t out_min, Float_t out_max, Float_t init_value);
void    QPR_Reset(QPR_t* controller, Float_t init_value);
void    QPR_Set_Output(QPR_t* controller, Float_t output);
Float_t QPR_Update(QPR_t* controller, Float_t now, Float_t target);
```

`bandwidth` 是半带宽（-3dB 带宽约为其 2 倍），通常取 5~20Hz。系数在 `QPR_Init` 内按
Tustin 离散化一次算好。`QPR_Update` 与 `PI_Update` 一致，误差在内部按 `target - now`
计算。

与 `PI_t` 的设计模式对照：

| 项 | `PI_t` | `QPR_t` |
|---|---|---|
| 结构体 | `param` / `_state` / `out` | `param` / `_state` / `out` |
| `Init` | 带 `init_value` | 带 `init_value` |
| `Update` 入参 | `(now, target)` | `(now, target)` |
| `Reset` | `PI_Reset(init_value)` | `QPR_Reset(init_value)` |
| 直接设置输出 | `PI_Set_Output` | `QPR_Set_Output` |

`PI_Set_Output` 设置的是积分状态，下一次输出从它继续；QPR 的输出每拍由 `kp*e + r` 重算，
`QPR_Set_Output` 只影响当前 `out`，下一次 `QPR_Update` 会覆盖——这是两者唯一的语义差异，
源于 QPR 没有积分输出状态。

## control/ac/droop

下垂控制。`f = f0 - m*P`，`V = V0 - n*Q`。并联运行类赛题的核心算法。

```c
void Droop_Init(Droop_t* controller, Float_t freq_noload, Float_t amp_noload,
                Float_t m, Float_t n, Float_t filter_cutoff, Float_t sample_freq);
void Droop_Reset(Droop_t* controller);
void Droop_Update(Droop_t* controller, Float_t p, Float_t q);
```

结果在 `out.freq` 与 `out.amplitude`。P/Q 内置低通，**不可省略**。

## control/ac/spwm

纯调制器：只做「幅值 + 相位 → 占空比」，不含测量与控制器。闭环由调用方把
`Sin_Analyzer` 与 `PI` / `QPR` 组合起来，并网由 `SPLL` 给相位。模块只依赖 `mbase`。

```c
void    SPWM_Init(SPWM_t* controller, Float_t pwm_freq, Float_t target_freq, Float_t amplitude);
void    SPWM_Reset(SPWM_t* controller);
void    SPWM_Set_Amplitude(SPWM_t* controller, Float_t amplitude);
void    SPWM_Set_Frequency(SPWM_t* controller, Float_t freq);
void    SPWM_Set_Phase(SPWM_t* controller, Float_t theta);
Float_t SPWM_Update(SPWM_t* controller);
```

`duty = 0.5 + 0.5 * amplitude * sin(theta)`，输出限幅 `[0.02, 0.98]`。**必须按
`pwm_freq` 的节奏调用**（PWM 中断里），每次调用推进一个 PWM 周期。

电压闭环（控制器换成 QPR 只需替换 `PI_Update` 那一步）：

```c
Sin_Analyzer_Update(&analyzer, v);
if (Sin_Analyzer_Data_Ready(&analyzer)) {
    if (analyzer.out.locked) {
        SPWM_Set_Amplitude(&spwm, PI_Update(&pi, analyzer.out.rms, target_rms));
    }
}
duty = SPWM_Update(&spwm);
```

并网/并联（SPLL 给相位；`u_D` 是 SOGI 重构的电网基波幅值，不能直接用瞬时 `fo` 做判据）：

```c
SPLL_1Ph_SOGI_Update(&spll, grid_v);
if (fabsf(spll.out.u_D) > lock_min_amp &&
    fabsf(spll.out.fo - target_freq) < lock_freq_tol) {
    SPWM_Set_Phase(&spwm, spll.out.theta);
    SPWM_Set_Frequency(&spwm, spll.out.fo);   // 可选
}
duty = SPWM_Update(&spwm);
```

**PI / QPR 增益**：控制器输出是**绝对调制比**而非增量，增益量纲是「调制比 / V」。
`kp` 项作用于 `(e - e_prev)` 本质是微分，而 `Sin_Analyzer` 的窗口是整整一个
工频周期，测量滞后大。无 LC 滤波的理想对象上 `kp = 0.01`、`ki = 0.02` 会满幅
振荡，实测可稳定取 `kp = 0.002`、`ki = 0.002`；实际 LC 对象按相位裕度整定。
`SPWM_Init` 的 `amplitude` 建议取 0.8，省掉启动爬升。

`SPWM` 内部不做测量，`Sin_Analyzer_Init` 由调用方完成：传给 `measure_freq` 的
必须是**采样率**（`pwm_freq`），不是 `target_freq`，传错会让 SOGI 系数和测频失配。

## measure/dc/dc_meter

直流量测量：窗口内平均值与纹波峰峰值。有限窗口应覆盖整数个开关周期；
`window_size == 0` 为无限窗口，每个采样点都更新，不再周期清零。
平均值用递推平均计算，不累加大数，长时间运行不会溢出。

```c
void    DC_Meter_Init(DC_Meter_t* analyzer, uint32_t window_size);
void    DC_Meter_Reset(DC_Meter_t* analyzer);
Float_t DC_Meter_Update(DC_Meter_t* analyzer, Float_t sample);
bool    DC_Meter_Data_Ready(DC_Meter_t* analyzer);
```

结果在 `out.average` / `out.ripple` / `out.min_value` / `out.max_value`。
`trigger.data_ready` 表示有新结果；调用 `DC_Meter_Data_Ready()` 会检查并清除它，
返回 `true` 表示本次读到了新结果。有限窗口每 `window_size` 点更新一次，无限窗口每个点都更新。

## measure/ac/sin_analyzer

正弦量测量：基于 SOGI 相位跟踪的基波有效值与频率测量，不再对原始信号做过零检测。

```c
void Sin_Analyzer_Init(Sin_Analyzer_t* analyzer, Float_t measure_freq,
                       Float_t min_freq, Float_t max_freq, Float_t zcd_threshold);
void Sin_Analyzer_Reset(Sin_Analyzer_t* analyzer);
void Sin_Analyzer_Update(Sin_Analyzer_t* analyzer, Float_t sample);
bool Sin_Analyzer_Data_Ready(Sin_Analyzer_t* analyzer);
```

内部嵌入 `SOGI_t`（`dsp/sogi`），直接用其 α/β 正交分量：`out.rms` 取 αβ 平方和
在一整个基波周期内的均方根，是**基波**有效值（不含谐波与直流），不是真 RMS；
`out.freq` 由重构基波 α 的上升过零间隔按 N 个周期块平均得到，不受 PLL 的 `fo` 纹波影响。
`zcd_threshold` 沿用旧字段名，现为最小基波有效值门限；`min_freq`/`max_freq` 兼作频率门禁，
启动前 2 个周期与频率块平均完成前都不输出。

输出字段：

| 字段 | 含义 |
|---|---|
| `rms` | 基波有效值（SOGI 带通口径） |
| `amplitude` | 基波峰值（= `rms`×√2） |
| `rms_total` | 真有效值，含谐波与直流（每点平方和整周期开方） |
| `dc_offset` | 输入直流分量（整周期平均） |
| `theta` | 基波相位，`[0, 2π)`，每采样点由 `Atan2_Fast(α, -β)` 更新，可直接用作 SPWM 调制相位 |
| `freq` | 跟踪频率，块平均 |
| `locked` | 输出是否可信（频率在范围内且幅值过门限） |

`trigger.data_ready` 用 `Sin_Analyzer_Data_Ready()` 检查并清除，每个基波周期只返回一次 `true`。

`sin_analyzer` 依赖 `dsp/sogi` 与 `dsp/atan2`，集成时这两个目录必须在 include 路径上。
SOGI 系数按额定频率（`GRID_FREQUENCY` 限幅到 `[min_freq, max_freq]`）整定：额定频率附近
rms/freq 准确；偏离额定较多时（如 51Hz）rms 有约 1% 的带通失配误差，60Hz 这类超范围输入
会被频率门禁整体拒绝。

## measure/ac/power_meter

单相功率测量：电压、电流各一路 SOGI 正交分解，按电压基波整周期平均，输出基波口径的
有功 / 无功 / 视在功率与功率因数。

```c
void Power_Meter_Init(Power_Meter_t* meter, Float_t sample_freq,
                      Float_t min_freq, Float_t max_freq);
void Power_Meter_Reset(Power_Meter_t* meter);
void Power_Meter_Update(Power_Meter_t* meter, Float_t voltage_sample, Float_t current_sample);
bool Power_Meter_Data_Ready(Power_Meter_t* meter);
```

`p = vα·iα + vβ·iβ`、`q = vβ·iα - vα·iβ` 在周期内平均后乘 0.5 换算到有效值口径；
`out.reactive_power` 以**感性为正**。`out.rms_voltage` / `out.rms_current` 为基波有效值，
`out.power_factor = P/S`。每个电压基波周期 `trigger.data_ready` 置位一次，
用 `Power_Meter_Data_Ready()` 检查并清除；`locked` 仍在 `out` 中，语义与 `sin_analyzer` 相同。
同样依赖 `dsp/sogi`，SOGI 按额定频率整定。

## measure/ac/spll

单相 SOGI 锁相环，取自 TI C2000 SolarLib（原版 IQ23 定点，此处改浮点并增加幅值归一化）。

```c
void SPLL_1Ph_SOGI_Init(SPLL_1ph_SOGI_t* analyzer, Float_t grid_freq, Float_t isr_freq,
                        Float_t omega_n, Float_t zeta);
void SPLL_1Ph_SOGI_Reset(SPLL_1ph_SOGI_t* analyzer);
void SPLL_1Ph_SOGI_Update(SPLL_1ph_SOGI_t* analyzer, Float_t ac_voltage);
void SPLL_1Ph_SOGI_Coeff_Calc(SPLL_1ph_SOGI_t* analyzer);
```

环路误差按 Park 后的 `sqrt(u_Q^2 + u_D^2)` 归一化，环路增益与输入幅值无关，输入可以直接
是实际采样值。环路滤波器按二阶系统整定：`kp = 2*zeta*omega_n/(2*pi)`、
`ki = omega_n^2/(2*pi)`，离散为 `b0 = kp + ki*Ts`、`b1 = -kp`；典型
`omega_n = 2*pi*20Hz`、`zeta = 0.707`，10s 仿真相位误差稳定在 0.89°（来自 Park 一拍延迟）。
`out.u_Q` / `out.u_D` 保留原始电压量纲，可用于幅值与锁定判断。

## measure/ac/thd

总谐波畸变率。窗口固定取一个基波周期 `N = fs/f0`，各次谐波自动落在整数 bin。

```c
void    THD_Init(THD_t* analyzer, Float_t sample_freq, Float_t fundamental_freq,
                 uint8_t max_order);
void    THD_Reset(THD_t* analyzer);
Float_t THD_Update(THD_t* analyzer, Float_t sample);
bool    THD_Data_Ready(THD_t* analyzer);
```

结果在 `out.fundamental` / `out.thd`（小数，0.05 表示 5%）。
`trigger.data_ready` 用 `THD_Data_Ready()` 检查并清除。最高分析 `THD_MAX_ORDER` 次。

## debug/print_adapt

串口格式化输出。`UART_ADDR` 指向串口，缓冲 256 字节。

```c
size_t Printf_Normal(const char* format, ...);   // 阻塞
size_t Printf_DMA(const char* format, ...);      // DMA
size_t Printf_IT(const char* format, ...);       // 中断
```

## debug/vofa

VOFA+ 上位机协议。

```c
#define Vofa_Printf(format, ...)
#define Vofa_FireWater(format, ...)
size_t Vofa_JustFloat(Float_t* _data, size_t _num);
```

## debug/debug

高速调试输出：环形缓冲区 + UART DMA，写路径只做 `memcpy`，不等待串口。
无结构体、无 Init；串口与缓冲区大小用宏配置，状态全部 `static` 在 `debug.c` 里。

```c
#define DEBUG_UART_ADDR     (&huart5)   // 发送用串口
#define DEBUG_BUFFER_SIZE   4096u       // >= 8 的 2 的幂

bool     Debug_Write(const void* data, uint16_t len);
bool     Debug_JustFloat(const Float_t* data, size_t num);
uint16_t Debug_Available(void);
uint32_t Debug_Dropped(void);
bool     Debug_Flush(void);
```

`Debug_Write` 只写入缓冲区（返回值表示是否全部写入）；主循环每圈调用一次 `Debug_Flush`，
它自己检查 UART 状态，DMA 发完自动回收并续发，不需要写任何 HAL 回调。
缓冲区满时只写剩余空间，丢弃字节数由 `Debug_Dropped()` 查询。
`Debug_JustFloat` 直接发 VOFA+ JustFloat 帧（数据 + `00 00 80 7F` 帧尾），空间不足整帧时整体丢弃并返回 `false`。
