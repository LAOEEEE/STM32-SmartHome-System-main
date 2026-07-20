# STM32-SmartHome-System

基于 STM32 的智能家居基础工程，当前已实现 DHT22 温湿度传感器驱动与串口日志输出。

## 硬件平台

| 项目 | 配置 |
|------|------|
| MCU | STM32F103VETx (Cortex-M3, 72 MHz) |
| 仿真器 | ST-Link / J-Link |
| 串口 | USART1，波特率 **115200**，8N1 |
| 传感器 | DHT22 温湿度传感器（单总线） |
| 指示灯 | LED_R (PB5) / LED_G (PB0) / LED_B (PB1) |

## 引脚分配

| 外设 | 引脚 | 说明 |
|------|------|------|
| DHT22 DATA | PA4 | 单总线，需外接 4.7k~10k 上拉电阻 |
| LED_R | PB5 | 红色指示灯 |
| LED_G | PB0 | 绿色指示灯 |
| LED_B | PB1 | 蓝色指示灯 |
| USART1 TX | PA9 | 串口输出 |
| USART1 RX | PA10 | 串口输入 |
| TIM1 | - | 用于 `delay_us` 微秒级延时（Prescaler=71，1 µs/tick） |

## 软件结构

```
STM32-SmartHome/
├── Core/
│   ├── Inc/            # 头文件 (main.h, dht22.h, tim.h, usart.h ...)
│   └── Src/            # 源文件 (main.c, dht22.c, tim.c, usart.c ...)
├── Drivers/            # STM32 HAL + CMSIS 库
├── cmake/
│   ├── gcc-arm-none-eabi.cmake
│   └── stm32cubemx/    # CubeMX 生成的构建脚本
├── build/              # 构建产物 (已被 .gitignore 忽略)
├── CMakeLists.txt
├── CMakePresets.json
├── STM32-SmartHome.ioc # CubeMX 工程配置
├── STM32F103xx_FLASH.ld
└── startup_stm32f103xe.s
```

## 关键模块说明

### 1. DHT22 驱动 (`Core/Inc/dht22.h`, `Core/Src/dht22.c`)

- **单总线协议**：主机起始信号（拉低 2ms → 拉高 30µs）→ 传感器响应（80µs 低 + 80µs 高）→ 40 位数据 → 校验
- **时基**：复用 `delay_us`（TIM1），位判定采用「高电平开始后延时 40µs 采样」法，比循环计数更稳定
- **临界区保护**：40 位数据读取期间 `__disable_irq()`，避免中断打断时序
- **采样限制**：DHT22 内部转换周期约 2s，**两次读取间隔不应小于 2 秒**

API：

```c
uint8_t DHT22_Read(float *temperature, float *humidity);
```

返回值：

| 返回值 | 宏 | 含义 |
|--------|----|------|
| 0 | `DHT22_OK` | 读取成功 |
| 1 | `DHT22_ERR_TIMEOUT` | 传感器未响应 / 接线异常 |
| 2 | `DHT22_ERR_CHECKSUM` | 校验和错误（信号干扰） |

调用示例：

```c
float temp, humi;
if (DHT22_Read(&temp, &humi) == DHT22_OK) {
    printf("T=%.1f C  H=%.1f %%\r\n", temp, humi);
}
HAL_Delay(2000);   /* 间隔 ≥ 2s */
```

### 2. 微秒延时 (`delay_us` in `main.c`)

基于 TIM1 轮询实现的阻塞式微秒延时：

```c
void delay_us(uint16_t us);   /* us 不能为 0，最大 65535 */
```

### 3. printf 重定向 (`main.c`)

- `__io_putchar(int ch)`：单字符输出接口（picolibc 路径使用）
- `_write(file, ptr, len)`：覆盖 syscalls.c 中的 weak 定义，**整块 buffer 一次发送**，效率更高
- 链接选项 `-u _printf_float` 已启用，支持 `%f` 浮点格式化输出

串口工具需设置为 **115200 8N1**，即可看到温湿度日志。

## 构建方法

### 依赖

- CMake ≥ 3.22
- `arm-none-eabi-gcc` 工具链
- Ninja（推荐）

### 命令行构建

```bash
# 配置
cmake --preset default      # 或使用 CMakePresets.json 中定义的 preset

# 编译
cmake --build build/Debug

# 烧录（示例：使用 ST-Link + OpenOCD）
openocd -f interface/stlink.cfg -f target/stm32f1x.cfg \
        -c "program build/Debug/STM32-SmartHome.elf verify reset exit"
```

### IDE

推荐使用 VS Code + CMake Tools + Cortex-Debug 插件，工程已包含 `.vscode/` 与 `CMakePresets.json` 配置。

## 运行效果

上电后，主循环每 2 秒读取一次 DHT22，并通过 USART1 输出：

```
T=23.5 C  H=56.7 %
T=23.6 C  H=56.8 %
```

若传感器未接好或信号异常，会输出对应的错误信息：

```
DHT22 no response
DHT22 checksum error
```

## 后续规划

- [ ] 接入更多传感器（光照、人体感应等）
- [ ] 通过 Wi-Fi / 蓝牙模块上报数据到云端
- [ ] OLED 屏幕本地显示
- [ ] 继电器控制家电通断

## 许可

仅供学习交流使用。
