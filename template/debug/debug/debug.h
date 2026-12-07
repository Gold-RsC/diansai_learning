#ifndef __DEBUG_H__
#define __DEBUG_H__

#include "mbase.h"
#include "stm32g4xx_hal.h"

/**
 * @brief 高速调试输出（环形缓冲区 + UART DMA）
 *
 * @details 所有状态都在 debug.c 里用 static 保存，不需要 Init，也不用传结构体。
 *          写操作只做 memcpy 与索引更新，不等待串口；数据先进入环形缓冲区，
 *          由 Debug_Flush() 交给 UART DMA 发送。Debug_Flush() 自己检查 UART 状态，
 *          DMA 发完自动回收并续发下一段，不需要在 HAL 回调里写任何代码。
 *
 *          使用步骤：
 *          1. 按实际接线修改 DEBUG_UART_ADDR / DEBUG_BUFFER_SIZE；
 *          2. 在控制中断或主循环中调用 Debug_Write() / Debug_JustFloat()；
 *          3. 主循环中每圈调用一次 Debug_Flush()。
 *
 * @note Debug_Write()/Debug_JustFloat() 必须由单一线程/中断调用（或调用方保证互斥）。
 *       Debug_Flush() 只应在主循环中调用。
 *       UART 需专用于本模块，不要与 Printf_Normal 等共用。
 */

/**
 * @brief 发送用串口
 *
 * @note CubeMX 生成的 usart.c 中定义；换串口时改这里。
 */
extern UART_HandleTypeDef huart5;
#define DEBUG_UART_ADDR (&huart5)

/**
 * @brief 环形缓冲区大小，必须是 >= 8 的 2 的幂
 */
#ifndef DEBUG_BUFFER_SIZE
#define DEBUG_BUFFER_SIZE 4096u
#endif

#if ((DEBUG_BUFFER_SIZE) < 8u) || (((DEBUG_BUFFER_SIZE) & ((DEBUG_BUFFER_SIZE) - 1u)) != 0u)
#error "DEBUG_BUFFER_SIZE must be a power of two >= 8"
#endif

/**
 * @brief 快速写入原始字节到环形缓冲区
 *
 * @param data 数据指针
 * @param len 数据长度
 * @return true 全部写入；false 缓冲区满，只写入了一部分
 *
 * @note 只做 memcpy 与索引更新，可在控制中断中调用；必须单写者。
 */
bool Debug_Write(const void* data, uint16_t len);

/**
 * @brief 发送一帧 Vofa JustFloat 数据
 *
 * @param data 浮点数组
 * @param num 浮点数个数
 * @return true 整帧入队；false 空间不足，整帧丢弃
 *
 * @note 数据与 0x00 0x00 0x80 0x7F 帧尾一起入队，不会发出半帧。
 */
bool Debug_JustFloat(const Float_t* data, size_t num);

/**
 * @brief 查询缓冲区中待发送的字节数
 *
 * @return uint16_t 待发送字节数
 */
uint16_t Debug_Available(void);

/**
 * @brief 查询因缓冲区满而丢弃的字节数
 *
 * @return uint32_t 累计丢弃字节数
 */
uint32_t Debug_Dropped(void);

/**
 * @brief 发送与续发（主循环每圈调用一次）
 *
 * @return true 本次启动了 DMA；false 正在发送或无数据
 *
 * @note 内部检查 UART 状态：DMA 发完自动回收空间并续发，
 *       不需要在 HAL_UART_TxCpltCallback 里写任何代码。
 */
bool Debug_Flush(void);

#endif
