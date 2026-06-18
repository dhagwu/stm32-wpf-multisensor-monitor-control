using System.Collections.ObjectModel;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using MultiSensorUpper.Models;
using MultiSensorUpper.Services;

namespace MultiSensorUpper.ViewModels.Pages;

public sealed partial class DashboardViewModel : ViewModels.ViewModelBase
{
    private readonly IDeviceStateService _deviceStateService;
    private readonly IProtocolClient _protocolClient;

    [ObservableProperty]
    private string _deviceText = "未读取";

    [ObservableProperty]
    private string _firmwareText = "-";

    [ObservableProperty]
    private string _modeText = "-";

    [ObservableProperty]
    private string _sensorStatusText = "-";

    [ObservableProperty]
    private string _alarmText = "无报警";

    [ObservableProperty]
    private string _alarmMaskText = "0";

    [ObservableProperty]
    private string _temperatureText = "-";

    [ObservableProperty]
    private string _potText = "-";

    [ObservableProperty]
    private string _rollText = "-";

    [ObservableProperty]
    private string _pitchText = "-";

    [ObservableProperty]
    private string _vibrationText = "-";

    [ObservableProperty]
    private string _accText = "-";

    [ObservableProperty]
    private string _gyroText = "-";

    [ObservableProperty]
    private string _sequenceText = "-";

    [ObservableProperty]
    private string _uptimeText = "-";

    [ObservableProperty]
    private string _lastUpdateText = "-";

    [ObservableProperty]
    private string _configText = "未读取";

    [ObservableProperty]
    private string _statsText = "未读取";

    public ObservableCollection<TelemetryData> RecentTelemetry { get; } = [];

    public DashboardViewModel(
        IDeviceStateService deviceStateService,
        IProtocolClient protocolClient)
    {
        _deviceStateService = deviceStateService;
        _protocolClient = protocolClient;

        _deviceStateService.InfoUpdated += (_, info) =>
        {
            RunOnUiThread(() => ApplyInfo(info));
        };

        _deviceStateService.StatusUpdated += (_, status) =>
        {
            RunOnUiThread(() => ApplyStatus(status));
        };

        _deviceStateService.ConfigUpdated += (_, config) =>
        {
            RunOnUiThread(() => ApplyConfig(config));
        };

        _deviceStateService.StatsUpdated += (_, stats) =>
        {
            RunOnUiThread(() => ApplyStats(stats));
        };

        _deviceStateService.TelemetryUpdated += (_, telemetry) =>
        {
            RunOnUiThread(() => ApplyTelemetry(telemetry));
        };

        if (_deviceStateService.LatestInfo is not null)
        {
            ApplyInfo(_deviceStateService.LatestInfo);
        }

        if (_deviceStateService.LatestStatus is not null)
        {
            ApplyStatus(_deviceStateService.LatestStatus);
        }

        if (_deviceStateService.LatestConfig is not null)
        {
            ApplyConfig(_deviceStateService.LatestConfig);
        }

        if (_deviceStateService.LatestStats is not null)
        {
            ApplyStats(_deviceStateService.LatestStats);
        }

        if (_deviceStateService.LatestTelemetry is not null)
        {
            ApplyTelemetry(_deviceStateService.LatestTelemetry);
        }

        foreach (TelemetryData item in _deviceStateService
                     .TelemetrySnapshot()
                     .Reverse()
                     .Take(80))
        {
            RecentTelemetry.Add(item);
        }
    }

    [RelayCommand]
    private async Task RefreshDeviceAsync()
    {
        try
        {
            await _protocolClient.GetInfoAsync();
            await _protocolClient.GetStatusAsync();
            await _protocolClient.GetConfigAsync();
            await _protocolClient.GetStatsAsync();
        }
        catch (Exception ex)
        {
            MessageBox.Show(
                ex.Message,
                "刷新设备信息失败",
                MessageBoxButton.OK,
                MessageBoxImage.Error);
        }
    }

    private void ApplyInfo(DeviceInfo info)
    {
        DeviceText = $"{info.DeviceName} / {info.DeviceId}";
        FirmwareText = $"FW {info.FirmwareVersion} / HW {info.HardwareVersion} / PROTO {info.ProtocolVersion}";
    }

    private void ApplyStatus(DeviceStatus status)
    {
        ModeText = status.ModeText;
        SensorStatusText = string.Join("、", status.SensorStatusItems);
        AlarmMaskText = status.AlarmMask.ToString();
        AlarmText = AlarmCatalog.GetAlarmText(status.AlarmMask);
    }

    private void ApplyConfig(DeviceConfig config)
    {
        ConfigText =
            $"TEL {config.TelemetryPeriodMs}ms，TempHi {config.TempHighC:F2}℃，TiltHi {config.TiltHighDegree:F2}°，VibHi {config.VibrationHighMg}mg，Buzzer {config.BuzzerEnabled}";
    }

    private void ApplyStats(CommStats stats)
    {
        StatsText =
            $"RX帧 {stats.RxFrames}，TX帧 {stats.TxFrames}，解析 {stats.ParsedFrames}，格式错误 {stats.FormatErrors}";
    }

    private void ApplyTelemetry(TelemetryData telemetry)
    {
        SequenceText = telemetry.Sequence.ToString();
        UptimeText = $"{telemetry.UptimeMs / 1000.0:F1}s";
        ModeText = telemetry.ModeText;

        SensorStatusText = string.Join("、", DeviceMaskHelper.GetSensorStatusItems(telemetry.SensorStatusMask));

        AlarmMaskText = telemetry.AlarmMask.ToString();
        AlarmText = AlarmCatalog.GetAlarmText(telemetry.AlarmMask);

        TemperatureText = $"{telemetry.TemperatureC:F2} ℃";
        PotText = $"{telemetry.PotPercent:F1} %";

        RollText = $"{telemetry.RollDegree:F2} °";
        PitchText = $"{telemetry.PitchDegree:F2} °";
        VibrationText = $"{telemetry.VibrationMg} mg";

        AccText = $"X={telemetry.AccXMg}, Y={telemetry.AccYMg}, Z={telemetry.AccZMg} mg";

        GyroText =
            $"X={telemetry.GyroXDps:F2}, Y={telemetry.GyroYDps:F2}, Z={telemetry.GyroZDps:F2} °/s";

        LastUpdateText = DateTime.Now.ToString("HH:mm:ss.fff");

        RecentTelemetry.Insert(0, telemetry);

        if (RecentTelemetry.Count > 80)
        {
            RecentTelemetry.RemoveAt(RecentTelemetry.Count - 1);
        }
    }

    private static void RunOnUiThread(Action action)
    {
        Application.Current.Dispatcher.BeginInvoke(action);
    }
}