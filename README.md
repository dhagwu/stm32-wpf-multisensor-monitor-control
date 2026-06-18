# STM32 WPF Multi-Sensor Monitor Control

STM32 多传感器监控与控制系统，由 WPF 上位机和 STM32F103 下位机节点组成。项目通过串口私有协议完成实时遥测、设备控制、报警处理、参数配置、自检和联调报告导出，重点展示 C#/.NET 上位机开发、嵌入式通信协议设计和软硬件联调能力。

## Repository Structure

```text
.
├── upper-computer/
│   └── MultiSensorUpper/      # WPF 上位机客户端
└── embedded-node/
    └── MultiSensorNode/       # STM32F103 下位机固件
```

## Features

- **WPF 上位机**：基于 MVVM 分层组织页面、服务和协议模块，支持串口扫描连接、实时仪表盘、报警中心、手动控制、参数配置、自检和报告导出。
- **串口协议**：基于 `$payload$` 帧格式实现命令封装与解析，支持半帧、粘包、连续帧处理，并解析 `ACK`、`ERR`、`TEL`、`EVT`、`STATUS`、`CONFIG`、`SELFTEST` 等帧。
- **STM32 下位机**：基于 STM32F103、HAL、CMake 工程组织，实现传感器采集、阈值报警、LED/蜂鸣器控制、按键事件、自检流程和 USART1 通信。
- **数据与报告**：上位机支持遥测记录、CSV/JSON 导出、串口日志导出和 Markdown 联调测试报告生成。

## Tech Stack

- C# / WPF / .NET / CommunityToolkit.Mvvm / System.IO.Ports
- Microsoft.Extensions.Hosting / Microsoft.Extensions.DependencyInjection
- STM32F103 / STM32 HAL / CMake / USART
- Private serial protocol / telemetry parsing / alarm mask handling

## Communication

默认串口参数：

```text
BaudRate: 115200
DataBits: 8
StopBits: 1
Parity: None
FlowControl: None
```

协议示例：

```text
$PING$
$GET,STATUS$
$SET,RATE,100$
$MODE,1$
$DO,LED,1,ON$
```

上位机命令会统一封装为 `$...$` 帧，下位机返回 `ACK/ERR` 响应、`TEL` 遥测帧和 `EVT` 事件帧。

## Build And Run

### Upper Computer

```powershell
cd upper-computer/MultiSensorUpper
dotnet restore
dotnet run
```

要求：Windows、.NET SDK，以及可用的 USB-TTL 串口设备。

### Embedded Node

```powershell
cd embedded-node/MultiSensorNode
cmake --preset Debug
cmake --build --preset Debug
```

要求：ARM GCC 工具链、CMake/Ninja、STM32F103C8T6 开发板及对应下载调试工具。也可以通过 STM32CubeIDE/CubeMX 打开 `MultiSensorNode.ioc` 进行配置和生成。

## Notes

本仓库用于学习、项目展示和简历作品集。`Drivers/` 中 STM32 HAL/CMSIS 等第三方或厂商代码遵循其原始许可。
