using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using MultiSensorUpper.Models;
using MultiSensorUpper.Services;

namespace MultiSensorUpper.ViewModels.Pages;

public sealed partial class ConfigViewModel : ViewModels.ViewModelBase
{
    private readonly IProtocolClient _protocolClient;
    private readonly IDeviceStateService _deviceStateService;

    [ObservableProperty]
    private int _rateMs = 100;

    [ObservableProperty]
    private double _tempHighC = 35.0;

    [ObservableProperty]
    private double _tiltHighDegree = 30.0;

    [ObservableProperty]
    private int _vibrationHighMg = 800;

    [ObservableProperty]
    private bool _autoUploadEnabled = true;

    [ObservableProperty]
    private bool _buzzerEnabled;

    [ObservableProperty]
    private string _configSummaryText = "未读取";

    [ObservableProperty]
    private string _lastOperationText = "暂无";

    public ConfigViewModel(
        IProtocolClient protocolClient,
        IDeviceStateService deviceStateService)
    {
        _protocolClient = protocolClient;
        _deviceStateService = deviceStateService;

        _deviceStateService.ConfigUpdated += (_, config) =>
        {
            Application.Current.Dispatcher.BeginInvoke(() =>
            {
                ApplyConfig(config);
            });
        };

        if (_deviceStateService.LatestConfig is not null)
        {
            ApplyConfig(_deviceStateService.LatestConfig);
        }
    }

    [RelayCommand]
    private async Task RefreshConfigAsync()
    {
        try
        {
            await _protocolClient.GetConfigAsync();
            LastOperationText = "配置读取成功";
        }
        catch (Exception ex)
        {
            ShowError("读取配置失败", ex);
        }
    }

    [RelayCommand]
    private async Task ApplyRateAsync()
    {
        int value = Math.Clamp(RateMs, 50, 5000);

        await ApplySetAsync("RATE", value);
        await _protocolClient.GetConfigAsync();
    }

    [RelayCommand]
    private async Task ApplyTempHighAsync()
    {
        int value = (int)Math.Round(TempHighC * 100);
        value = Math.Clamp(value, 0, 12500);

        await ApplySetAsync("TEMP_HI", value);
        await _protocolClient.GetConfigAsync();
    }

    [RelayCommand]
    private async Task ApplyTiltHighAsync()
    {
        int value = (int)Math.Round(TiltHighDegree * 100);
        value = Math.Clamp(value, 0, 9000);

        await ApplySetAsync("TILT_HI", value);
        await _protocolClient.GetConfigAsync();
    }

    [RelayCommand]
    private async Task ApplyVibrationHighAsync()
    {
        int value = Math.Clamp(VibrationHighMg, 0, 5000);

        await ApplySetAsync("VIB_HI", value);
        await _protocolClient.GetConfigAsync();
    }

    [RelayCommand]
    private async Task ApplyAutoUploadAsync()
    {
        await ApplySetAsync("AUTO_UPLOAD", AutoUploadEnabled ? 1 : 0);
        await _protocolClient.GetConfigAsync();
    }

    [RelayCommand]
    private async Task ApplyBuzzerAsync()
    {
        await ApplySetAsync("BUZZER", BuzzerEnabled ? 1 : 0);
        await _protocolClient.GetConfigAsync();
    }

    [RelayCommand]
    private async Task DisableBuzzerAsync()
    {
        BuzzerEnabled = false;

        await ApplySetAsync("BUZZER", 0);
        await _protocolClient.GetConfigAsync();
    }

    [RelayCommand]
    private async Task ApplyAllAsync()
    {
        try
        {
            await _protocolClient.SetAsync("RATE", Math.Clamp(RateMs, 50, 5000));
            await _protocolClient.SetAsync("TEMP_HI", Math.Clamp((int)Math.Round(TempHighC * 100), 0, 12500));
            await _protocolClient.SetAsync("TILT_HI", Math.Clamp((int)Math.Round(TiltHighDegree * 100), 0, 9000));
            await _protocolClient.SetAsync("VIB_HI", Math.Clamp(VibrationHighMg, 0, 5000));
            await _protocolClient.SetAsync("AUTO_UPLOAD", AutoUploadEnabled ? 1 : 0);
            await _protocolClient.SetAsync("BUZZER", BuzzerEnabled ? 1 : 0);

            await _protocolClient.GetConfigAsync();

            LastOperationText = "全部配置已下发";
        }
        catch (Exception ex)
        {
            ShowError("下发全部配置失败", ex);
        }
    }

    private async Task ApplySetAsync(string name, int value)
    {
        try
        {
            await _protocolClient.SetAsync(name, value);
            LastOperationText = $"{DateTime.Now:HH:mm:ss} SET {name}={value} 成功";
        }
        catch (Exception ex)
        {
            ShowError($"SET {name} 失败", ex);
        }
    }

    private void ApplyConfig(DeviceConfig config)
    {
        RateMs = config.TelemetryPeriodMs;
        TempHighC = config.TempHighC;
        TiltHighDegree = config.TiltHighDegree;
        VibrationHighMg = config.VibrationHighMg;
        AutoUploadEnabled = config.AutoUploadEnabled;
        BuzzerEnabled = config.BuzzerEnabled;

        ConfigSummaryText =
            $"RATE={config.TelemetryPeriodMs}ms, TEMP_HI={config.TempHighC:F2}℃, TILT_HI={config.TiltHighDegree:F2}°, VIB_HI={config.VibrationHighMg}mg, AUTO_UPLOAD={config.AutoUploadEnabled}, BUZZER={config.BuzzerEnabled}";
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