using MultiSensorUpper.Models;

namespace MultiSensorUpper.Services;

public sealed class FinalCheckService : IFinalCheckService
{
    private readonly ISerialPortService _serialPortService;
    private readonly IProtocolClient _protocolClient;
    private readonly IDeviceStateService _deviceStateService;
    private readonly IDataRecordService _dataRecordService;

    public FinalCheckService(
        ISerialPortService serialPortService,
        IProtocolClient protocolClient,
        IDeviceStateService deviceStateService,
        IDataRecordService dataRecordService)
    {
        _serialPortService = serialPortService;
        _protocolClient = protocolClient;
        _deviceStateService = deviceStateService;
        _dataRecordService = dataRecordService;
    }

    public async Task<IReadOnlyList<DiagnosticItem>> RunFinalCheckAsync(
        bool runSelfTest,
        CancellationToken cancellationToken = default)
    {
        List<DiagnosticItem> items = [];

        if (!_serialPortService.IsOpen)
        {
            items.Add(Fail(
                "串口连接",
                "串口未连接",
                "请先连接 CH340 对应 COM 口。"));

            return items;
        }

        items.Add(Pass(
            "串口连接",
            $"已连接：{_serialPortService.CurrentPortName}"));

        try
        {
            await _protocolClient.PingAsync(cancellationToken);

            items.Add(Pass(
                "PING",
                "下位机响应正常"));
        }
        catch (Exception ex)
        {
            items.Add(Fail(
                "PING",
                ex.Message,
                "检查 CH340 连接、波特率、STM32 程序和供电。"));

            return items;
        }

        try
        {
            await _protocolClient.GetInfoAsync(cancellationToken);

            DeviceInfo? info = _deviceStateService.LatestInfo;

            if (info is not null)
            {
                items.Add(Pass(
                    "设备信息",
                    $"{info.DeviceName} / {info.DeviceId} / FW {info.FirmwareVersion}"));
            }
            else
            {
                items.Add(Warning(
                    "设备信息",
                    "未获取到设备信息",
                    "检查 GET INFO 响应解析。"));
            }
        }
        catch (Exception ex)
        {
            items.Add(Fail(
                "设备信息",
                ex.Message,
                "检查 INFO 协议解析。"));
        }

        try
        {
            await _protocolClient.GetStatusAsync(cancellationToken);

            DeviceStatus? status = _deviceStateService.LatestStatus;

            if (status is not null)
            {
                if (status.SensorStatusMask == 31)
                {
                    items.Add(Pass(
                        "传感器状态",
                        "sensor_status_mask = 31，全部模块在线"));
                }
                else
                {
                    items.Add(Warning(
                        "传感器状态",
                        $"sensor_status_mask = {status.SensorStatusMask}",
                        "检查 ADC、DS18B20、MPU6050、KEY、UART 对应模块状态。"));
                }

                if (status.AlarmMask == 0)
                {
                    items.Add(Pass(
                        "报警状态",
                        "alarm_mask = 0，无报警"));
                }
                else
                {
                    items.Add(Warning(
                        "报警状态",
                        $"alarm_mask = {status.AlarmMask}，{AlarmCatalog.GetAlarmText(status.AlarmMask)}",
                        "如果是故意触发报警，用于展示报警中心功能，则可以保留；最终演示建议说明原因。"));
                }
            }
        }
        catch (Exception ex)
        {
            items.Add(Fail(
                "状态读取",
                ex.Message,
                "检查 GET STATUS。"));
        }

        try
        {
            await _protocolClient.GetConfigAsync(cancellationToken);

            DeviceConfig? config = _deviceStateService.LatestConfig;

            if (config is not null)
            {
                if (config.BuzzerEnabled)
                {
                    items.Add(Warning(
                        "蜂鸣器安全",
                        "BuzzerEnabled = True",
                        "最终演示建议 SET BUZZER 0，避免持续蜂鸣。"));
                }
                else
                {
                    items.Add(Pass(
                        "蜂鸣器安全",
                        "BuzzerEnabled = False"));
                }

                if (config.AutoUploadEnabled)
                {
                    items.Add(Pass(
                        "自动上传",
                        "AutoUploadEnabled = True"));
                }
                else
                {
                    items.Add(Warning(
                        "自动上传",
                        "AutoUploadEnabled = False",
                        "实时仪表盘依赖 TEL 自动上传，建议 SET AUTO_UPLOAD 1。"));
                }
            }
        }
        catch (Exception ex)
        {
            items.Add(Fail(
                "配置读取",
                ex.Message,
                "检查 GET CONFIG。"));
        }

        try
        {
            await _protocolClient.GetStatsAsync(cancellationToken);

            CommStats? stats = _deviceStateService.LatestStats;

            if (stats is not null)
            {
                if (stats.FormatErrors == 0 && stats.UnknownCommands == 0)
                {
                    items.Add(Pass(
                        "通信统计",
                        $"FormatErrors={stats.FormatErrors}, UnknownCommands={stats.UnknownCommands}"));
                }
                else
                {
                    items.Add(Warning(
                        "通信统计",
                        $"FormatErrors={stats.FormatErrors}, UnknownCommands={stats.UnknownCommands}",
                        "检查上位机命令格式和协议解析。"));
                }
            }
        }
        catch (Exception ex)
        {
            items.Add(Warning(
                "通信统计",
                ex.Message,
                "GET STATS 失败不影响基础控制，但建议排查。"));
        }

        if (runSelfTest)
        {
            await RunSelfTestAsync(items, cancellationToken);
        }
        else
        {
            SelfTestResult? latestSelfTest = _deviceStateService.LatestSelfTest;

            if (latestSelfTest is null)
            {
                items.Add(Warning(
                    "自检",
                    "尚未执行 SELF_TEST",
                    "最终报告前建议执行一次自检。"));
            }
            else if (latestSelfTest.IsPassed)
            {
                items.Add(Pass(
                    "自检",
                    "SELF_TEST 通过"));
            }
            else
            {
                items.Add(Fail(
                    "自检",
                    $"SELF_TEST 异常，result_mask={latestSelfTest.ResultMask}",
                    "检查对应硬件模块。"));
            }
        }

        if (_deviceStateService.LatestTelemetry is not null)
        {
            items.Add(Pass(
                "遥测数据",
                $"已接收 TEL，Seq={_deviceStateService.LatestTelemetry.Sequence}"));
        }
        else
        {
            items.Add(Warning(
                "遥测数据",
                "尚未收到 TEL",
                "检查 AUTO_UPLOAD 是否开启。"));
        }

        if (_dataRecordService.RecordCount > 0)
        {
            items.Add(Pass(
                "数据记录",
                $"已记录 {_dataRecordService.RecordCount} 条遥测数据"));
        }
        else
        {
            items.Add(Warning(
                "数据记录",
                "尚未记录数据",
                "最终演示建议记录 10 秒左右并导出 CSV/JSON。"));
        }

        return items;
    }

    private async Task RunSelfTestAsync(
        List<DiagnosticItem> items,
        CancellationToken cancellationToken)
    {
        try
        {
            await _protocolClient.SetAsync("BUZZER", 1, cancellationToken);
            await _protocolClient.ActAsync("SELF_TEST", cancellationToken);

            SelfTestResult result = await WaitSelfTestResultAsync(
                TimeSpan.FromSeconds(6),
                cancellationToken);

            if (result.IsPassed)
            {
                items.Add(Pass(
                    "自检",
                    "SELF_TEST 通过"));
            }
            else
            {
                items.Add(Fail(
                    "自检",
                    $"SELF_TEST 异常，result_mask={result.ResultMask}",
                    "检查 LED、蜂鸣器、ADC、DS18B20、MPU6050、UART。"));
            }
        }
        catch (Exception ex)
        {
            items.Add(Fail(
                "自检",
                ex.Message,
                "检查 SELF_TEST 流程。"));
        }
        finally
        {
            try
            {
                await _protocolClient.SetAsync("BUZZER", 0, cancellationToken);
            }
            catch
            {
                // 避免关闭蜂鸣器失败覆盖自检结果
            }
        }
    }

    private Task<SelfTestResult> WaitSelfTestResultAsync(
        TimeSpan timeout,
        CancellationToken cancellationToken)
    {
        TaskCompletionSource<SelfTestResult> tcs = new(
            TaskCreationOptions.RunContinuationsAsynchronously);

        void Handler(object? sender, SelfTestResult result)
        {
            _deviceStateService.SelfTestUpdated -= Handler;
            tcs.TrySetResult(result);
        }

        _deviceStateService.SelfTestUpdated += Handler;

        _ = Task.Run(async () =>
        {
            try
            {
                await Task.Delay(timeout, cancellationToken);
                _deviceStateService.SelfTestUpdated -= Handler;
                tcs.TrySetException(new TimeoutException("等待 SELFTEST 结果超时。"));
            }
            catch (OperationCanceledException)
            {
                _deviceStateService.SelfTestUpdated -= Handler;
                tcs.TrySetCanceled(cancellationToken);
            }
        }, cancellationToken);

        return tcs.Task;
    }

    private static DiagnosticItem Pass(string name, string result)
    {
        return new DiagnosticItem
        {
            Name = name,
            Severity = DiagnosticSeverity.Pass,
            Result = result
        };
    }

    private static DiagnosticItem Warning(
        string name,
        string result,
        string suggestion)
    {
        return new DiagnosticItem
        {
            Name = name,
            Severity = DiagnosticSeverity.Warning,
            Result = result,
            Suggestion = suggestion
        };
    }

    private static DiagnosticItem Fail(
        string name,
        string result,
        string suggestion)
    {
        return new DiagnosticItem
        {
            Name = name,
            Severity = DiagnosticSeverity.Fail,
            Result = result,
            Suggestion = suggestion
        };
    }
}