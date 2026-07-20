/* USER CODE BEGIN Includes */
#include "dht22.h"
/* USER CODE END Includes */

/* 超时计数阈值：循环等待电平翻转的最大次数，超过即判定超时 */
#define DHT22_TIMEOUT         10000

/* 数据位判定采样点: 位'0'高电平≈26us, 位'1'高电平≈70us。
 * 在高电平开始后延时 40us 再采样: 仍为高=>'1', 已拉低=>'0'。
 * 该方法基于 delay_us 的精确时基, 比循环计数更稳定。 */
#define DHT22_BIT_SAMPLE_US   40

/**
 * @brief  等待引脚电平变为指定值，带超时
 * @retval 0=成功等到, 1=超时
 */
static uint8_t DHT22_WaitPin(GPIO_PinState state)
{
    uint16_t timeout = 0;
    while (DHT22_READ() != state)
    {
        if (++timeout > DHT22_TIMEOUT)
        {
            return 1; /* 超时 */
        }
    }
    return 0;
}

/**
 * @brief  读取 DHT22 温湿度
 */
uint8_t DHT22_Read(float *temperature, float *humidity)
{
    uint8_t  data[5] = {0};
    uint8_t  i, j;
    uint8_t  rc = DHT22_OK;

    /* ---- 1. 主机发起起始信号 ---- */
    /* 主机输出, 拉低 ≥1ms */
    DHT22_SET_OUTPUT();
    DHT22_LOW();
    HAL_Delay(2);           /* 2ms 拉低，满足 DHT22 起始要求 */

    /* 主机拉高 20~40us 后释放总线 */
    DHT22_HIGH();
    delay_us(30);

    /* 切换为输入, 上拉, 等待传感器响应 */
    DHT22_SET_INPUT();

    /* ---- 2. 传感器响应: 80us 低 + 80us 高 ---- */
    if (DHT22_WaitPin(GPIO_PIN_RESET)) { rc = DHT22_ERR_TIMEOUT; goto exit; } /* 等待传感器拉低 */
    if (DHT22_WaitPin(GPIO_PIN_SET))    { rc = DHT22_ERR_TIMEOUT; goto exit; } /* 等待传感器拉高 */
    if (DHT22_WaitPin(GPIO_PIN_RESET)) { rc = DHT22_ERR_TIMEOUT; goto exit; } /* 等待传感器拉低(开始传数据) */

    /* ---- 3. 读取 40bit 数据 (关中断, 防止时序被打断) ---- */
    __disable_irq();
    for (i = 0; i < 5; i++)
    {
        for (j = 0; j < 8; j++)
        {
            /* 等待 50us 低电平结束 (数据位高电平开始) */
            if (DHT22_WaitPin(GPIO_PIN_SET))
            {
                __enable_irq();
                rc = DHT22_ERR_TIMEOUT;
                goto exit;
            }

            /* 高电平开始后延时 40us 再采样判定该位 */
            delay_us(DHT22_BIT_SAMPLE_US);
            data[i] <<= 1;
            if (DHT22_READ() == GPIO_PIN_SET)
            {
                data[i] |= 0x01;   /* 仍为高 => 位 '1' (70us 高电平) */

                /* 等待高电平结束, 进入下一位的 50us 低电平 */
                if (DHT22_WaitPin(GPIO_PIN_RESET))
                {
                    __enable_irq();
                    rc = DHT22_ERR_TIMEOUT;
                    goto exit;
                }
            }
            /* 若为 '0', 此时引脚已自然拉低, 直接进入下一位循环 */
        }
    }
    __enable_irq();

    /* ---- 4. 校验和 ---- */
    if ((uint8_t)(data[0] + data[1] + data[2] + data[3]) != data[4])
    {
        rc = DHT22_ERR_CHECKSUM;
        goto exit;
    }

    /* ---- 5. 数据解析 ---- */
    /* 湿度: 16bit, 范围 0~100%RH, 分辨率 0.1% */
    *humidity = (float)((data[0] << 8) | data[1]) / 10.0f;

    /* 温度: 16bit, 最高位为符号位, 分辨率 0.1℃ */
    uint16_t raw_t = ((data[2] & 0x7F) << 8) | data[3];
    *temperature = (float)raw_t / 10.0f;
    if (data[2] & 0x80)
    {
        *temperature = -(*temperature);
    }

exit:
    /* 读取结束后恢复总线为输入高阻态(外部上拉) */
    DHT22_SET_INPUT();
    return rc;
}
