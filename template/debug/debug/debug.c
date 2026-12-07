#include "debug.h"

#define DEBUG_MASK (DEBUG_BUFFER_SIZE - 1u)

/* 全部状态放这里，上电即为 0，不需要 Init */
static uint8_t debug_buffer[DEBUG_BUFFER_SIZE];

static volatile uint16_t debug_head;     // 写索引（生产者）
static volatile uint16_t debug_tail;     // 读索引（DMA 完成）
static volatile uint16_t debug_tx_len;   // 本次 DMA 发送长度
static volatile bool debug_tx_busy;      // DMA 发送中
static volatile uint32_t debug_dropped;  // 缓冲区满时丢弃的字节数

bool Debug_Write(const void* data, uint16_t len) {
    if (len == 0u) {
        return true;
    }

    const uint8_t* src = (const uint8_t*)data;
    uint16_t head = debug_head;
    uint16_t tail = debug_tail;
    uint16_t used = (uint16_t)(head - tail);
    uint16_t free = (uint16_t)(DEBUG_BUFFER_SIZE - used);

    bool ok = true;
    if (len > free) {
        debug_dropped += (uint32_t)(len - free);
        len = free;
        ok  = false;
    }

    uint16_t pos   = (uint16_t)(head & DEBUG_MASK);
    uint16_t first = (uint16_t)(DEBUG_BUFFER_SIZE - pos);
    if (first > len) {
        first = len;
    }

    memcpy(&debug_buffer[pos], src, first);
    if (len > first) {
        memcpy(debug_buffer, src + first, (size_t)(len - first));
    }

    debug_head = (uint16_t)(head + len);
    return ok;
}

bool Debug_JustFloat(const Float_t* data, size_t num) {
    static const uint8_t frame_tail[4] = {0x00u, 0x00u, 0x80u, 0x7Fu};

    size_t len = num * sizeof(Float_t);

    /* 单帧比整个缓冲区还大时直接丢弃 */
    if (len > (size_t)(DEBUG_BUFFER_SIZE - 4u)) {
        debug_dropped += (uint32_t)len;
        return false;
    }

    uint16_t need = (uint16_t)(len + 4u);
    uint16_t used = (uint16_t)(debug_head - debug_tail);
    uint16_t free = (uint16_t)(DEBUG_BUFFER_SIZE - used);

    /* 剩余空间不足整帧时整体丢弃，避免上位机收到半帧 */
    if (free < need) {
        debug_dropped += (uint32_t)need;
        return false;
    }

    Debug_Write(data, (uint16_t)len);
    Debug_Write(frame_tail, 4u);
    return true;
}

uint16_t Debug_Available(void) {
    return (uint16_t)(debug_head - debug_tail);
}

uint32_t Debug_Dropped(void) {
    return debug_dropped;
}

bool Debug_Flush(void) {
    UART_HandleTypeDef* huart = DEBUG_UART_ADDR;

    if (debug_tx_busy) {
        /* 还在发就等下一圈；TX 不忙了说明已完成（或出错），回收本段 */
        if (huart->gState == HAL_UART_STATE_BUSY_TX ||
            huart->gState == HAL_UART_STATE_BUSY_TX_RX) {
            return false;
        }

        debug_tail = (uint16_t)(debug_tail + debug_tx_len);
        debug_tx_len  = 0u;
        debug_tx_busy = false;
    }

    uint16_t tail = debug_tail;
    uint16_t used = (uint16_t)(debug_head - tail);
    if (used == 0u) {
        return false;
    }

    uint16_t pos = (uint16_t)(tail & DEBUG_MASK);
    uint16_t len = (uint16_t)(DEBUG_BUFFER_SIZE - pos);
    if (len > used) {
        len = used;
    }

    debug_tx_len  = len;
    debug_tx_busy = true;

    HAL_UART_Transmit_DMA(huart, &debug_buffer[pos], len);
    return true;
}
