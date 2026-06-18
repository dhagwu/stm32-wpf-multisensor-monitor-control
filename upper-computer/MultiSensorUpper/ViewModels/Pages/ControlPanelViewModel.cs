using System.Collections.ObjectModel;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using MultiSensorUpper.Models;
using MultiSensorUpper.Services;

namespace MultiSensorUpper.ViewModels.Pages;

public sealed partial class ControlPanelViewModel : ViewModels.ViewModelBase
{
    private readonly IProtocolClient _protocolClient;
    private readonly IDeviceStateService _deviceStateService;

    [ObservableProperty]
    private int _selectedLedChannel = 1;

    [ObservableProperty]
    private int _ledBrightness = 500;

    [ObservableProperty]
    private string _modeText = "-";

    [ObservableProperty]
    private string _ledStateText = "-";

    [ObservableProperty]
    private string _buzzerStateText = "-";

    [ObservableProperty]
    private string _lastCommandText = "暂无";

    public ObservableCollection<int> LedChannels { get; } = [1, 2, 3, 4];

    public ControlPanelViewModel(
        IProtocolClient protocolClient,
        IDeviceStateService deviceStateService)
    {
        _protocolClient = protocolClient;
        _deviceStateService = deviceStateService;

        _deviceStateService.TelemetryUpdated += (_, telemetry) =>
        {
            Application.Current.Dispatcher.BeginInvoke(() =>
            {
                ModeText = telemetry.ModeText;
                LedStateText = $"led_mask = {telemetry.LedMask}";
                BuzzerStateText = $"buzzer_state = {telemetry.BuzzerState}";
            });
        };

        if (_deviceStateService.LatestTelemetry is not null)
        {
            TelemetryData telemetry = _deviceStateService.LatestTelemetry;
            ModeText = telemetry.ModeText;
            LedStateText = $"led_mask = {telemetry.LedMask}";
            BuzzerStateText = $"buzzer_state = {telemetry.BuzzerState}";
        }
    }

    [RelayCommand]
    private async Task EnterManualModeAsync()
    {
        await ExecuteCommandAsync(
            "进入手动模式",
            async () => await _protocolClient.ModeAsync(1));
    }

    [RelayCommand]
    private async Task ReturnMonitorModeAsync()
    {
        await ExecuteCommandAsync(
            "返回监控模式",
            async () => await _protocolClient.ModeAsync(0));
    }

    [RelayCommand]
    private async Task LedOnAsync()
    {
        await EnsureManualModeAsync();

        await ExecuteCommandAsync(
            $"LED{SelectedLedChannel} ON",
            async () => await _protocolClient.DoAsync(
                "LED",
                SelectedLedChannel.ToString(),
                "ON"));
    }

    [RelayCommand]
    private async Task LedOffAsync()
    {
        await EnsureManualModeAsync();

        await ExecuteCommandAsync(
            $"LED{SelectedLedChannel} OFF",
            async () => await _protocolClient.DoAsync(
                "LED",
                SelectedLedChannel.ToString(),
                "OFF"));
    }

    [RelayCommand]
    private async Task LedBlinkAsync()
    {
        await EnsureManualModeAsync();

        await ExecuteCommandAsync(
            $"LED{SelectedLedChannel} BLINK",
            async () => await _protocolClient.DoAsync(
                "LED",
                SelectedLedChannel.ToString(),
                "BLINK"));
    }

    [RelayCommand]
    private async Task SetLedBrightnessAsync()
    {
        await EnsureManualModeAsync();

        int brightness = Math.Clamp(LedBrightness, 0, 1000);

        await ExecuteCommandAsync(
            $"LED{SelectedLedChannel} BRI {brightness}",
            async () => await _protocolClient.DoAsync(
                "LED",
                SelectedLedChannel.ToString(),
                "BRI",
                brightness.ToString()));
    }

    [RelayCommand]
    private async Task AllLedOffAsync()
    {
        await EnsureManualModeAsync();

        try
        {
            for (int channel = 1; channel <= 4; channel++)
            {
                await _protocolClient.DoAsync(
                    "LED",
                    channel.ToString(),
                    "OFF");
            }

            LastCommandText = "全部 LED 已关闭";
        }
        catch (Exception ex)
        {
            ShowError("关闭全部 LED 失败", ex);
        }
    }

    [RelayCommand]
    private async Task BuzzerTestAsync()
    {
        try
        {
            await EnsureManualModeAsync();

            LastCommandText = "蜂鸣器安全测试中...";

            await _protocolClient.SetAsync("BUZZER", 1);
            await _protocolClient.DoAsync("BUZZ", "200");
            await Task.Delay(300);
            await _protocolClient.SetAsync("BUZZER", 0);

            LastCommandText = "蜂鸣器安全测试完成，已关闭 BUZZER";
        }
        catch (Exception ex)
        {
            ShowError("蜂鸣器测试失败", ex);

            try
            {
                await _protocolClient.DoAsync("BUZZ", "OFF");
                await _protocolClient.SetAsync("BUZZER", 0);
            }
            catch
            {
                // 避免二次异常覆盖原始错误
            }
        }
    }

    [RelayCommand]
    private async Task BuzzerOffAsync()
    {
        try
        {
            await _protocolClient.DoAsync("BUZZ", "OFF");
            await _protocolClient.SetAsync("BUZZER", 0);

            LastCommandText = "蜂鸣器已关闭，BUZZER=0";
        }
        catch (Exception ex)
        {
            ShowError("关闭蜂鸣器失败", ex);
        }
    }

    [RelayCommand]
    private async Task ClearAlarmAsync()
    {
        await ExecuteCommandAsync(
            "清除报警",
            async () => await _protocolClient.ActAsync("CLEAR_ALARM"));
    }

    [RelayCommand]
    private async Task CalImuAsync()
    {
        await ExecuteCommandAsync(
            "IMU 校准",
            async () => await _protocolClient.ActAsync("CAL_IMU"));
    }

    private async Task EnsureManualModeAsync()
    {
        if (_deviceStateService.LatestTelemetry?.Mode == 1 ||
            _deviceStateService.LatestStatus?.Mode == 1)
        {
            return;
        }

        await _protocolClient.ModeAsync(1);
    }

    private async Task ExecuteCommandAsync(
        string actionName,
        Func<Task> action)
    {
        try
        {
            await action();
            LastCommandText = $"{DateTime.Now:HH:mm:ss} {actionName} 成功";
        }
        catch (Exception ex)
        {
            ShowError($"{actionName} 失败", ex);
        }
    }

    private static void ShowError(string title, Exception ex)
    {
        MessageBox.Show(
            ex.Message,
            title,
            MessageBoxButton.OK,
            MessageBoxImage.Error);
    }
}