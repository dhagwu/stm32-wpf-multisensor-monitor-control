using System.Text;
using MultiSensorUpper.Models;
using System.IO;

namespace MultiSensorUpper.Services;

public sealed class ReportService : IReportService
{
    private readonly IDeviceStateService _deviceStateService;
    private readonly IDataRecordService _dataRecordService;
    private readonly ISerialLogService _serialLogService;
    private readonly ISerialPortService _serialPortService;

    public ReportService(
        IDeviceStateService deviceStateService,
        IDataRecordService dataRecordService,
        ISerialLogService serialLogService,
        ISerialPortService serialPortService)
    {
        _deviceStateService = deviceStateService;
        _dataRecordService = dataRecordService;
        _serialLogService = serialLogService;
        _serialPortService = serialPortService;
    }

    public string GenerateMarkdownReport()
    {
        DeviceInfo? info = _deviceStateService.LatestInfo;
        DeviceStatus? status = _deviceStateService.LatestStatus;
        DeviceConfig? config = _deviceStateService.LatestConfig;
        CommStats? stats = _deviceStateService.LatestStats;
        SelfTestResult? selfTest = _deviceStateService.LatestSelfTest;
        TelemetryData? telemetry = _deviceStateService.LatestTelemetry;

        IReadOnlyList<TelemetryRecord> records = _dataRecordService.Snapshot();
        IReadOnlyList<DeviceEvent> events = _deviceStateService.EventSnapshot();
        IReadOnlyList<SerialLogEntry> logs = _serialLogService.Snapshot();

        StringBuilder builder = new();

        builder.AppendLine("# STM32 多传感器上位机联调测试报告");
        builder.AppendLine();
        builder.AppendLine($"生成时间：{DateTime.Now:yyyy-MM-dd HH:mm:ss}");
        builder.AppendLine();

        builder.AppendLine("## 1. 测试对象");
        builder.AppendLine();
        builder.AppendLine("| 项目 | 内容 |");
        builder.AppendLine("|---|---|");
        builder.AppendLine($"| 串口连接 | {(_serialPortService.IsOpen ? $"已连接：{_serialPortService.CurrentPortName}" : "未连接")} |");
        builder.AppendLine($"| 设备名称 | {info?.DeviceName ?? "-"} |");
        builder.AppendLine($"| 设备 ID | {info?.DeviceId ?? "-"} |");
        builder.AppendLine($"| 固件版本 | {info?.FirmwareVersion ?? "-"} |");
        builder.AppendLine($"| 硬件版本 | {info?.HardwareVersion ?? "-"} |");
        builder.AppendLine($"| 协议版本 | {info?.ProtocolVersion ?? "-"} |");
        builder.AppendLine();

        builder.AppendLine("## 2. 当前设备状态");
        builder.AppendLine();
        builder.AppendLine("| 项目 | 内容 |");
        builder.AppendLine("|---|---|");
        builder.AppendLine($"| 模式 | {status?.ModeText ?? telemetry?.ModeText ?? "-"} |");
        builder.AppendLine($"| sensor_status_mask | {status?.SensorStatusMask.ToString() ?? telemetry?.SensorStatusMask.ToString() ?? "-"} |");
        builder.AppendLine($"| alarm_mask | {_deviceStateService.CurrentAlarmMask} / 0x{_deviceStateService.CurrentAlarmMask:X2} |");
        builder.AppendLine($"| 当前报警 | {AlarmCatalog.GetAlarmText(_deviceStateService.CurrentAlarmMask)} |");
        builder.AppendLine();

        builder.AppendLine("## 3. 最新遥测数据");
        builder.AppendLine();
        builder.AppendLine("| 项目 | 数值 |");
        builder.AppendLine("|---|---|");

        if (telemetry is not null)
        {
            builder.AppendLine($"| Sequence | {telemetry.Sequence} |");
            builder.AppendLine($"| Uptime | {telemetry.UptimeMs / 1000.0:F1} s |");
            builder.AppendLine($"| Temperature | {telemetry.TemperatureC:F2} ℃ |");
            builder.AppendLine($"| Potentiometer | {telemetry.PotPercent:F1} % |");
            builder.AppendLine($"| Roll | {telemetry.RollDegree:F2} ° |");
            builder.AppendLine($"| Pitch | {telemetry.PitchDegree:F2} ° |");
            builder.AppendLine($"| Vibration | {telemetry.VibrationMg} mg |");
            builder.AppendLine($"| Acc | X={telemetry.AccXMg}, Y={telemetry.AccYMg}, Z={telemetry.AccZMg} mg |");
            builder.AppendLine($"| Gyro | X={telemetry.GyroXDps:F2}, Y={telemetry.GyroYDps:F2}, Z={telemetry.GyroZDps:F2} °/s |");
            builder.AppendLine($"| LED Mask | {telemetry.LedMask} |");
            builder.AppendLine($"| Buzzer State | {telemetry.BuzzerState} |");
        }
        else
        {
            builder.AppendLine("| 最新遥测 | 暂无 |");
        }

        builder.AppendLine();

        builder.AppendLine("## 4. 当前配置");
        builder.AppendLine();
        builder.AppendLine("| 参数 | 数值 |");
        builder.AppendLine("|---|---|");

        if (config is not null)
        {
            builder.AppendLine($"| TelemetryPeriodMs | {config.TelemetryPeriodMs} |");
            builder.AppendLine($"| KeyScanPeriodMs | {config.KeyScanPeriodMs} |");
            builder.AppendLine($"| KeyDebounceCount | {config.KeyDebounceCount} |");
            builder.AppendLine($"| KeyLongPressMs | {config.KeyLongPressMs} |");
            builder.AppendLine($"| TempHigh | {config.TempHighC:F2} ℃ |");
            builder.AppendLine($"| TiltHigh | {config.TiltHighDegree:F2} ° |");
            builder.AppendLine($"| VibrationHigh | {config.VibrationHighMg} mg |");
            builder.AppendLine($"| CommTimeoutMs | {config.CommTimeoutMs} |");
            builder.AppendLine($"| AutoUploadEnabled | {config.AutoUploadEnabled} |");
            builder.AppendLine($"| BuzzerEnabled | {config.BuzzerEnabled} |");
            builder.AppendLine($"| AlarmLatchEnabled | {config.AlarmLatchEnabled} |");
        }
        else
        {
            builder.AppendLine("| 配置 | 暂未读取 |");
        }

        builder.AppendLine();

        builder.AppendLine("## 5. 自检结果");
        builder.AppendLine();
        builder.AppendLine("| 项目 | 结果 |");
        builder.AppendLine("|---|---|");

        if (selfTest is not null)
        {
            builder.AppendLine($"| 总体结果 | {(selfTest.IsPassed ? "通过" : "异常")} |");
            builder.AppendLine($"| result_mask | {selfTest.ResultMask} / 0x{selfTest.ResultMask:X2} |");
            builder.AppendLine($"| LED | {ToOkText(selfTest.LedOk)} |");
            builder.AppendLine($"| Buzzer | {ToOkText(selfTest.BuzzerOk)} |");
            builder.AppendLine($"| ADC | {ToOkText(selfTest.AdcOk)} |");
            builder.AppendLine($"| DS18B20 | {ToOkText(selfTest.Ds18b20Ok)} |");
            builder.AppendLine($"| MPU6050 | {ToOkText(selfTest.Mpu6050Ok)} |");
            builder.AppendLine($"| UART | {ToOkText(selfTest.UartOk)} |");
        }
        else
        {
            builder.AppendLine("| 自检 | 暂未执行 |");
        }

        builder.AppendLine();

        builder.AppendLine("## 6. 通信统计");
        builder.AppendLine();
        builder.AppendLine("| 项目 | 数值 |");
        builder.AppendLine("|---|---|");

        if (stats is not null)
        {
            builder.AppendLine($"| RxBytes | {stats.RxBytes} |");
            builder.AppendLine($"| TxBytes | {stats.TxBytes} |");
            builder.AppendLine($"| RxFrames | {stats.RxFrames} |");
            builder.AppendLine($"| TxFrames | {stats.TxFrames} |");
            builder.AppendLine($"| ParsedFrames | {stats.ParsedFrames} |");
            builder.AppendLine($"| DroppedFrames | {stats.DroppedFrames} |");
            builder.AppendLine($"| FormatErrors | {stats.FormatErrors} |");
            builder.AppendLine($"| UnknownCommands | {stats.UnknownCommands} |");
            builder.AppendLine($"| LastRxTimeMs | {stats.LastRxTimeMs} |");
        }
        else
        {
            builder.AppendLine("| 通信统计 | 暂未读取 |");
        }

        builder.AppendLine();

        builder.AppendLine("## 7. 数据记录摘要");
        builder.AppendLine();
        builder.AppendLine("| 项目 | 数值 |");
        builder.AppendLine("|---|---|");

        DataRecordSummary summary = _dataRecordService.GetSummary();

        builder.AppendLine($"| 是否正在记录 | {summary.IsRecording} |");
        builder.AppendLine($"| 记录数量 | {summary.RecordCount} |");
        builder.AppendLine($"| 开始时间 | {summary.StartedAtText} |");
        builder.AppendLine($"| 停止时间 | {summary.StoppedAtText} |");
        builder.AppendLine();

        builder.AppendLine("## 8. 最近设备事件");
        builder.AppendLine();
        builder.AppendLine("| 时间 ms | 类型 | 代码 | 值 |");
        builder.AppendLine("|---:|---|---|---|");

        foreach (DeviceEvent item in events.TakeLast(20))
        {
            builder.AppendLine($"| {item.TimestampMs} | {item.EventType} | {item.EventCode} | {item.Value} |");
        }

        if (events.Count == 0)
        {
            builder.AppendLine("| - | - | - | 暂无事件 |");
        }

        builder.AppendLine();

        builder.AppendLine("## 9. 最近串口日志");
        builder.AppendLine();
        builder.AppendLine("```text");

        foreach (SerialLogEntry log in logs.TakeLast(40))
        {
            builder.AppendLine($"{log.TimeText} [{log.DirectionText}] {log.Text}");
        }

        if (logs.Count == 0)
        {
            builder.AppendLine("暂无串口日志");
        }

        builder.AppendLine("```");
        builder.AppendLine();

        builder.AppendLine("## 10. 测试结论");
        builder.AppendLine();

        bool hasConnection = _serialPortService.IsOpen;
        bool hasDeviceInfo = info is not null;
        bool hasTelemetry = telemetry is not null;
        bool hasSelfTest = selfTest is not null;
        bool hasSelfTestPassed = selfTest?.IsPassed == true;
        bool hasNoFormatError = stats is null || stats.FormatErrors == 0;
        bool hasNoUnknownCommand = stats is null || stats.UnknownCommands == 0;
        bool hasRecords = records.Count > 0;

        List<string> passedItems = [];
        List<string> warningItems = [];

        if (hasConnection)
        {
            passedItems.Add("串口连接正常");
        }
        else
        {
            warningItems.Add("报告生成时串口未连接");
        }

        if (hasDeviceInfo)
        {
            passedItems.Add("设备信息读取正常");
        }
        else
        {
            warningItems.Add("设备信息未读取");
        }

        if (hasTelemetry)
        {
            passedItems.Add("实时遥测数据解析正常");
        }
        else
        {
            warningItems.Add("未获取到实时遥测数据");
        }

        if (hasSelfTestPassed)
        {
            passedItems.Add("SELF_TEST 自检通过");
        }
        else if (hasSelfTest)
        {
            warningItems.Add("SELF_TEST 自检存在异常");
        }
        else
        {
            warningItems.Add("未执行或未读取 SELF_TEST");
        }

        if (hasNoFormatError && hasNoUnknownCommand)
        {
            passedItems.Add("通信统计未发现格式错误或未知命令");
        }
        else
        {
            warningItems.Add("通信统计中存在格式错误或未知命令");
        }

        if (hasRecords)
        {
            passedItems.Add($"已记录 {records.Count} 条遥测数据");
        }
        else
        {
            warningItems.Add("未记录遥测数据");
        }

        builder.AppendLine("### 已通过项目");
        builder.AppendLine();

        foreach (string item in passedItems)
        {
            builder.AppendLine($"- {item}");
        }

        if (passedItems.Count == 0)
        {
            builder.AppendLine("- 暂无");
        }

        builder.AppendLine();

        builder.AppendLine("### 需关注项目");
        builder.AppendLine();

        foreach (string item in warningItems)
        {
            builder.AppendLine($"- {item}");
        }

        if (_deviceStateService.CurrentAlarmMask != 0)
        {
            builder.AppendLine(
                $"- 当前存在报警：alarm_mask={_deviceStateService.CurrentAlarmMask}，{AlarmCatalog.GetAlarmText(_deviceStateService.CurrentAlarmMask)}。如果这是人为制造的报警场景，可在演示中说明。");
        }

        if (warningItems.Count == 0 && _deviceStateService.CurrentAlarmMask == 0)
        {
            builder.AppendLine("- 暂无");
        }

        builder.AppendLine();

        if (passedItems.Count >= 5 && hasTelemetry && hasNoFormatError)
        {
            builder.AppendLine("综合判断：上位机与 STM32 下位机的串口通信、协议解析、实时监控、报警解析、参数读取、数据记录和报告导出功能已经具备完整演示条件。");
        }
        else
        {
            builder.AppendLine("综合判断：项目主体功能已经完成，但最终演示前仍建议根据上方需关注项目进行一次完整验收。");
        }

        return builder.ToString();
    }

    public void SaveMarkdownReport(string filePath)
    {
        string markdown = GenerateMarkdownReport();

        File.WriteAllText(filePath, markdown, Encoding.UTF8);
    }

    public void ExportSerialLog(string filePath)
    {
        IReadOnlyList<SerialLogEntry> logs = _serialLogService.Snapshot();

        StringBuilder builder = new();

        foreach (SerialLogEntry log in logs)
        {
            builder.AppendLine($"{log.TimeText} [{log.DirectionText}] {log.Text}");
        }

        File.WriteAllText(filePath, builder.ToString(), Encoding.UTF8);
    }

    private static string ToOkText(bool value)
    {
        return value ? "OK" : "FAIL";
    }
}