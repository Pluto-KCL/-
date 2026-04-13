# 嵌入式小项目 — ESP32 LED 与传感器示例

基于 **ESP-IDF** 框架的 ESP32 嵌入式小项目，演示 GPIO 控制与 ADC 传感器读取。

## 项目功能

| 模块 | 说明 |
|------|------|
| LED 控制 | 支持常灭、常亮、慢闪、快闪、SOS 五种模式，通过 FreeRTOS 任务驱动 |
| 传感器 | 读取 ADC 通道电压，转换为温度值（NTC 热敏电阻 B 参数方程） |
| 主控逻辑 | FreeRTOS 任务协作，通过队列传递传感器数据，根据温度自动切换 LED 模式 |

## 硬件连接

```
ESP32            外设
GPIO2  -------> LED（串联 220Ω 电阻到 GND）
GPIO34 <------- NTC 热敏电阻分压（3.3V — 10kΩ — GPIO34 — NTC — GND）
```

## 开发环境

- ESP-IDF v5.x（[安装说明](https://docs.espressif.com/projects/esp-idf/zh_CN/latest/esp32/get-started/)）
- CMake ≥ 3.16
- Python 3.8+

## 编译与烧录

```bash
# 配置目标芯片
idf.py set-target esp32

# 编译
idf.py build

# 烧录并打开串口监视器（替换 /dev/ttyUSB0 为实际端口）
idf.py -p /dev/ttyUSB0 flash monitor
```

## 项目结构

```
.
├── CMakeLists.txt          # 顶层构建文件
├── main/
│   ├── CMakeLists.txt      # 主组件构建文件
│   ├── main.c              # 应用入口，FreeRTOS 任务创建
│   ├── led_control.c/h     # LED 控制模块
│   └── sensor.c/h          # 传感器（ADC）模块
└── README.md
```

## 串口输出示例

```
I (500)  SENSOR: Temperature = 25.3 °C
I (500)  MAIN:   LED mode -> SLOW_BLINK
I (1500) SENSOR: Temperature = 38.7 °C
I (1500) MAIN:   LED mode -> FAST_BLINK
I (2500) SENSOR: Temperature = 65.1 °C
I (2500) MAIN:   LED mode -> SOS
```

## 许可证

MIT