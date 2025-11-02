#ifndef __ADC_H__
#define __ADC_H__

#include "sys.h"

void adc_init(void);
uint32_t adc_get_result(uint32_t ch);

// DMA 方式采样 API
// 启动 ADC+DMA 连续采样到用户提供的缓冲区（循环模式）
// ch: ADC_CHANNEL_x，例如 ADC_CHANNEL_1
// buf: 目标缓冲区（uint16_t，每项存放一次转换结果，右对齐 12-bit 有效）
// len: 缓冲区长度（>= 2，建议为 2 的幂）
HAL_StatusTypeDef adc_dma_start(uint32_t ch, uint16_t *buf, uint32_t len);

// 停止 ADC+DMA 采样
void adc_dma_stop(void);

// 从 DMA 缓冲区读取一个“最近值”（基于 DMA 计数器推算，非原子，足够用于大多数场景）
// 返回 0xFFFF 表示未启动或参数非法
// uint16_t adc_dma_get_latest(void);

// // 计算当前缓冲区的简单平均（会遍历 len 个元素，注意开销）
// // 返回 0xFFFF 表示未启动或参数非法
// uint16_t adc_dma_get_average(void);

#endif