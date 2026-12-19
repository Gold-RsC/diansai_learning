# Issues

待修问题清单。一条一个问题，**三行内说清：在哪 / 什么现象 / 怎么改**。
改掉的直接删，不留 changelog。

---

## 1. driver / print_adapt 缺外部生成的头文件

`config_hrtim.h` 要 `hrtim.h`、`config_adc.h` 要 `adc.h` 与 `stm32g474xx.h`、`print_adapt.h` 要 `usart.h`，
这些文件不在仓库里，单独编译直接停在 fatal error，牵连 `config_hrtim.c`、`config_adc.c`、`print_adapt.c`、`vofa.c`。
补一份最小声明（句柄 `hhrtim1` / `hadc1..5` / `huart5` + 用到的枚举）即可自洽。
