# STM32 多传感器监控与控制上位机

## 1. 项目简介

本项目是一个基于 WPF 的 STM32 多传感器监控与控制上位机系统，用于通过串口与 STM32F103C8T6 下位机进行通信，实现实时数据采集、设备状态监控、报警解析、手动控制、参数配置、自检、数据记录和测试报告导出等功能。

项目重点展示上位机开发能力，包括串口通信、私有协议解析、MVVM 架构设计、实时数据展示、异常处理和工程化封装。

## 2. 系统组成

系统由三部分组成：

- STM32F103C8T6 下位机
- CH340 USB-TTL 串口模块
- WPF 上位机客户端

通信方式：

- 串口通信
- 波特率：115200
- 数据位：8
- 停止位：1
- 校验位：None
- 流控：None

## 3. 技术栈

- C#
- WPF
- .NET
- MVVM
- CommunityToolkit.Mvvm
- System.IO.Ports
- Microsoft.Extensions.DependencyInjection
- 自定义串口协议
- Markdown / CSV / JSON 数据导出

## 4. 功能模块

### 串口连接

- 扫描 COM 口
- 连接 / 断开串口
- 发送原始命令
- 显示 TX / RX 日志

### 协议解析

- 支持 `$...$` 帧格式
- 支持半帧、粘包、连续帧解析
- 支持 ACK / ERR / TEL / EVT / STATUS / CONFIG / SELFTEST 等帧类型
- 支持 TEL / EVT 穿插情况下的命令响应匹配

### 实时仪表盘

- 显示设备信息
- 显示运行模式
- 显示温度、电位器、姿态、振动数据
- 显示传感器状态
- 显示最新遥测数据表格

### 报警中心

- 解析 alarm_mask
- 显示 VIB_HIGH、MPU6050_ERROR、DS18B20_ERROR 等报警项
- 显示设备 EVT 事件
- 支持确认报警和清除报警

### 手动控制

- MODE 0 / MODE 1 切换
- LED 开启、关闭、闪烁、亮度控制
- 蜂鸣器安全测试
- IMU 校准
- 清除报警

### 参数配置

- 读取下位机配置
- 设置上传周期
- 设置温度阈值
- 设置倾角阈值
- 设置振动阈值
- 设置 AUTO_UPLOAD
- 设置 BUZZER

### 自检

- 执行 SELF_TEST
- 显示 LED、蜂鸣器、ADC、DS18B20、MPU6050、UART 自检结果
- 自检完成后自动关闭蜂鸣器

### 数据记录与报告导出

- 开始 / 停止遥测数据记录
- 导出 CSV
- 导出 JSON
- 导出串口日志 TXT
- 生成 Markdown 联调测试报告

## 5. 串口协议

协议帧格式：

```text
$payload$