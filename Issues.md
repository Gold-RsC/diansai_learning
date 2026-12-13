# Issues

待修问题清单。一条一个问题，**三行内说清：在哪 / 什么现象 / 怎么改**。
改掉的直接删，不留 changelog。

---

## 1. sliding 的 out 兼作累加器，会被 clamp 卡死

`template/filter/sliding/sliding.c` —— `out` 既是递推累加器又是对外输出，每步还被 `clamp` 截断。
累加器一旦被截断递推就错了：输入越出 `[out_min, out_max]` 后滤波器卡在限幅值不恢复。
把累加量挪进 `_state` 单独存，`out` 只做对外输出。

## 2. driver / print_adapt 缺外部生成的头文件

`config_hrtim.h` 要 `hrtim.h`、`config_adc.h` 要 `adc.h` 与 `stm32g474xx.h`、`print_adapt.h` 要 `usart.h`，
这些文件不在仓库里，单独编译直接停在 fatal error，牵连 `config_hrtim.c`、`config_adc.c`、`dcdc.c`、`print_adapt.c`、`vofa.c`。
补一份最小声明（句柄 `hhrtim1` / `hadc1..5` / `huart5` + 用到的枚举）即可自洽。

## 3. topology/dcdc 是废弃代码，补头文件也编不过

`template/topology/dcdc/dcdc.c` 用 `Kalman_t`（实际是 `Kalman_Filter_t`）、`CADC_Calibrate_mv`（已删除）、调用未声明的 `DCDC_Update`，还用裸 `float` 和旧的 `()` 参数表。
建议删除整个 `template/topology/dcdc` 或重写，不要只补头文件。
