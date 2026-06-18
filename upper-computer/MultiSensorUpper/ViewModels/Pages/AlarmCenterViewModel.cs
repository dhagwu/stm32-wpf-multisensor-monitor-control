using System.Collections.ObjectModel;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using MultiSensorUpper.Models;
using MultiSensorUpper.Services;

namespace MultiSensorUpper.ViewModels.Pages;

public sealed partial class AlarmCenterViewModel : ViewModels.ViewModelBase
{
    private readonly IDeviceStateService _deviceStateService;
    private readonly IProtocolClient _protocolClient;

    [ObservableProperty]
    private int _currentAlarmMask;

    [ObservableProperty]
    private string _currentAlarmMaskText = "0";

    [ObservableProperty]
    private string _summaryText = "无报警";

    public ObservableCollection<AlarmDisplayItem> ActiveAlarms { get; } = [];

    public ObservableCollection<DeviceEvent> Events { get; } = [];

    public AlarmCenterViewModel(
        IDeviceStateService deviceStateService,
        IProtocolClient protocolClient)
    {
        _deviceStateService = deviceStateService;
        _protocolClient = protocolClient;

        _deviceStateService.AlarmMaskUpdated += (_, alarmMask) =>
        {
            RunOnUiThread(() => ApplyAlarmMask(alarmMask));
        };

        _deviceStateService.DeviceEventReceived += (_, deviceEvent) =>
        {
            RunOnUiThread(() => AddEvent(deviceEvent));
        };

        ApplyAlarmMask(_deviceStateService.CurrentAlarmMask);

        foreach (DeviceEvent item in _deviceStateService
                     .EventSnapshot()
                     .Reverse()
                     .Take(200))
        {
            Events.Add(item);
        }
    }

    [RelayCommand]
    private async Task RefreshStatusAsync()
    {
        try
        {
            await _protocolClient.GetStatusAsync();
        }
        catch (Exception ex)
        {
            MessageBox.Show(
                ex.Message,
                "刷新状态失败",
                MessageBoxButton.OK,
                MessageBoxImage.Error);
        }
    }

    [RelayCommand]
    private async Task AckAlarmAsync()
    {
        try
        {
            await _protocolClient.ActAsync("ACK_ALARM");
        }
        catch (Exception ex)
        {
            MessageBox.Show(
                ex.Message,
                "确认报警失败",
                MessageBoxButton.OK,
                MessageBoxImage.Error);
        }
    }

    [RelayCommand]
    private async Task ClearAlarmAsync()
    {
        try
        {
            await _protocolClient.ActAsync("CLEAR_ALARM");
            await _protocolClient.GetStatusAsync();
        }
        catch (Exception ex)
        {
            MessageBox.Show(
                ex.Message,
                "清除报警失败",
                MessageBoxButton.OK,
                MessageBoxImage.Error);
        }
    }

    private void ApplyAlarmMask(int alarmMask)
    {
        CurrentAlarmMask = alarmMask;
        CurrentAlarmMaskText = $"{alarmMask} / 0x{alarmMask:X2}";
        SummaryText = AlarmCatalog.GetAlarmText(alarmMask);

        ActiveAlarms.Clear();

        foreach (AlarmDisplayItem item in AlarmCatalog.BuildActiveItems(alarmMask))
        {
            ActiveAlarms.Add(item);
        }
    }

    private void AddEvent(DeviceEvent deviceEvent)
    {
        Events.Insert(0, deviceEvent);

        if (Events.Count > 200)
        {
            Events.RemoveAt(Events.Count - 1);
        }
    }

    private static void RunOnUiThread(Action action)
    {
        Application.Current.Dispatcher.BeginInvoke(action);
    }
}