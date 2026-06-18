using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using MultiSensorUpper.Models;
using MultiSensorUpper.Services;

namespace MultiSensorUpper.ViewModels.Pages;

public sealed partial class SelfTestViewModel : ViewModels.ViewModelBase
{
    private readonly IProtocolClient _protocolClient;
    private readonly IDeviceStateService _deviceStateService;

    [ObservableProperty]
    private string _summaryText = "未执行";

    [ObservableProperty]
    private string _ledText = "-";

    [ObservableProperty]
    private string _buzzerText = "-";

    [ObservableProperty]
    private string _adcText = "-";

    [ObservableProperty]
    private string _ds18b20Text = "-";

    [ObservableProperty]
    private string _mpu6050Text = "-";

    [ObservableProperty]
    private string _uartText = "-";

    [ObservableProperty]
    private string _resultMaskText = "-";

    [ObservableProperty]
    private string _lastOperationText = "暂无";

    public SelfTestViewModel(
        IProtocolClient protocolClient,
        IDeviceStateService deviceStateService)
    {
        _protocolClient = protocolClient;
        _deviceStateService = deviceStateService;

        _deviceStateService.SelfTestUpdated += (_, result) =>
        {
            Application.Current.Dispatcher.BeginInvoke(() =>
            {
                ApplySelfTestResult(result);
            });
        };

        if (_deviceStateService.LatestSelfTest is not null)
        {
            ApplySelfTestResult(_deviceStateService.LatestSelfTest);
        }
    }

    [RelayCommand]
    private async Task StartSelfTestAsync()
    {
        Task<SelfTestResult> waitTask = WaitForSelfTestResultAsync(TimeSpan.FromSeconds(6));

        try
        {
            SummaryText = "自检执行中...";
            LastOperationText = "正在启动 SELF_TEST";

            await _protocolClient.SetAsync("BUZZER", 1);
            await _protocolClient.ActAsync("SELF_TEST");

            SelfTestResult result = await waitTask;

            ApplySelfTestResult(result);

            LastOperationText = "SELF_TEST 完成";
        }
        catch (Exception ex)
        {
            ShowError("执行自检失败", ex);
            SummaryText = "自检失败";
        }
        finally
        {
            try
            {
                await _protocolClient.SetAsync("BUZZER", 0);
            }
            catch
            {
                // 避免关闭蜂鸣器失败覆盖自检结果
            }
        }
    }

    [RelayCommand]
    private async Task GetSelfTestAsync()
    {
        try
        {
            await _protocolClient.GetSelfTestAsync();
            LastOperationText = "读取 SELFTEST 成功";
        }
        catch (Exception ex)
        {
            ShowError("读取 SELFTEST 失败", ex);
        }
    }

    private Task<SelfTestResult> WaitForSelfTestResultAsync(TimeSpan timeout)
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
            await Task.Delay(timeout);

            _deviceStateService.SelfTestUpdated -= Handler;

            tcs.TrySetException(
                new TimeoutException("等待 SELFTEST 结果超时。"));
        });

        return tcs.Task;
    }

    private void ApplySelfTestResult(SelfTestResult result)
    {
        SummaryText = result.IsPassed ? "自检通过" : "自检存在异常";

        LedText = ToOkText(result.LedOk);
        BuzzerText = ToOkText(result.BuzzerOk);
        AdcText = ToOkText(result.AdcOk);
        Ds18b20Text = ToOkText(result.Ds18b20Ok);
        Mpu6050Text = ToOkText(result.Mpu6050Ok);
        UartText = ToOkText(result.UartOk);

        ResultMaskText = $"{result.ResultMask} / 0x{result.ResultMask:X2}";
    }

    private static string ToOkText(bool value)
    {
        return value ? "OK" : "FAIL";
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