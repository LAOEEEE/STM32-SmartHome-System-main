#ifndef __DHT22_H
#define __DHT22_H

#include "main.h"

/* 统一使用 CubeMX 生成的引脚定义 (PA4) */
#define DHT22_PORT          DHT22_DATA_GPIO_Port
#define DHT22_PIN           DHT22_DATA_Pin

/* 引脚方向切换：DHT22 单总线需在输出(主机驱动)与输入(读取从机)间切换 */
#define DHT22_SET_OUTPUT()  do { \
    GPIO_InitTypeDef GPIO_InitStruct = {0}; \
    GPIO_InitStruct.Pin   = DHT22_PIN; \
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP; \
    GPIO_InitStruct.Pull  = GPIO_NOPULL; \
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH; \
    HAL_GPIO_Init(DHT22_PORT, &GPIO_InitStruct); \
} while(0)

#define DHT22_SET_INPUT()   do { \
    GPIO_InitTypeDef GPIO_InitStruct = {0}; \
    GPIO_InitStruct.Pin  = DHT22_PIN; \
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT; \
    GPIO_InitStruct.Pull = GPIO_PULLUP; \
    HAL_GPIO_Init(DHT22_PORT, &GPIO_InitStruct); \
} while(0)

#define DHT22_HIGH()        HAL_GPIO_WritePin(DHT22_PORT, DHT22_PIN, GPIO_PIN_SET)
#define DHT22_LOW()         HAL_GPIO_WritePin(DHT22_PORT, DHT22_PIN, GPIO_PIN_RESET)
#define DHT22_READ()        HAL_GPIO_ReadPin(DHT22_PORT, DHT22_PIN)

/* 读取结果 */
#define DHT22_OK            0
#define DHT22_ERR_TIMEOUT   1   /* 时序超时（传感器未响应或接线异常） */
#define DHT22_ERR_CHECKSUM  2   /* 校验和错误 */

/**
 * @brief  从 DHT22 读取温湿度（阻塞，约 4~5ms）
 * @note   DHT22 采样间隔 ≥ 2s，调用频率不要高于 0.5Hz
 * @param  temperature [out] 温度，单位 ℃（含 1 位小数，如 23.5）
 * @param  humidity    [out] 湿度，单位 %RH（含 1 位小数，如 56.7）
 * @retval DHT22_OK / DHT22_ERR_TIMEOUT / DHT22_ERR_CHECKSUM
 */
uint8_t DHT22_Read(float *temperature, float *humidity);

#endif /* __DHT22_H */
