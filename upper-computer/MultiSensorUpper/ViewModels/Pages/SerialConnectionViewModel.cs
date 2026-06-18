using System.Collections.ObjectModel;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using MultiSensorUpper.Models;
using MultiSensorUpper.Protocol;
using MultiSensorUpper.Services;

namespace MultiSensorUpper.ViewModels.Pages;

public sealed partial class SerialConnectionViewModel : ViewModels.ViewModelBase
{
    private readonly ISerialPortService _serialPortService;
    private readonly ISerialLogService _serialLogService;
    private readonly IProtocolClient _protocolClient;

    [ObservableProperty]
    private string? _selectedPortName;

    [ObservableProperty]
    private int _selectedBaudRate = 115200;

    [ObservableProperty]
    private string _sendText = "$PING$";

    [ObservableProperty]
    private bool _isConnected;

    [ObservableProperty]
    private string _connectionText = "未连接";

    [ObservableProperty]
    private int _parsedFrameCount;

    [ObservableProperty]
    private string _lastProtocolFrameText = "暂无";

    [ObservableProperty]
    private string _lastProtocolFrameKind = "None";

    public ObservableCollection<string> PortNames { get; } = [];

    public ObservableCollection<int> BaudRates { get; } =
    [
        9600,
        19200,
        38400,
        57600,
        115200
    ];

    public ObservableCollection<SerialLogEntry> RecentLogs { get; } = [];

    public SerialConnectionViewModel(
        ISerialPortService serialPortService,
        ISerialLogService serialLogService,
        IProtocolClient protocolClient)
    {
        _serialPortService = serialPortService;
        _serialLogService = serialLogService;
        _protocolClient = protocolClient;

        _serialPortService.ConnectionChanged += (_, _) =>
        {
            RunOnUiThread(RefreshConnectionState);
        };

        _serialLogService.LogAdded += (_, entry) =>
        {
            RunOnUiThread(() =>
            {
                RecentLogs.Add(entry);

                if (RecentLogs.Count > 200)
                {
                    RecentLogs.RemoveAt(0);
                }
            });
        };

        _protocolClient.ParsedFrameReceived += (_, parsedFrame) =>
        {
            RunOnUiThread(() =>
            {
                ParsedFrameCount++;
                LastProtocolFrameKind = parsedFrame.Name;
                LastProtocolFrameText = parsedFrame.Frame.RawText;
            });
        };

        foreach (SerialLogEntry entry in _serialLogService.Snapshot().TakeLast(200))
        {
            RecentLogs.Add(entry);
        }

        RefreshPorts();
        RefreshConnectionState();
    }

    partial void OnSelectedPortNameChanged(string? value)
    {
        ConnectCommand.NotifyCanExecuteChanged();
    }

    partial void OnSendTextChanged(string value)
    {
        SendCommand.NotifyCanExecuteChanged();
    }

    [RelayCommand]
    private void RefreshPorts()
    {
        string? oldSelected = SelectedPortName;

        PortNames.Clear();

        foreach (string portName in _serialPortService.GetAvailablePortNames())
        {
            PortNames.Add(portName);
        }

        if (oldSelected is not null && PortNames.Contains(oldSelected))
        {
            SelectedPortName = oldSelected;
        }
        else
        {
            SelectedPortName = PortNames.FirstOrDefault();
        }

        ConnectCommand.NotifyCanExecuteChanged();
    }

    [RelayCommand(CanExecute = nameof(CanConnect))]
    private async Task ConnectAsync()
    {
        if (SelectedPortName is null)
        {
            return;
        }

        try
        {
            _serialPortService.Open(SelectedPortName, SelectedBaudRate);
            RefreshConnectionState();

            await InitializeDeviceAfterConnectAsync();
        }
        catch (Exception ex)
        {
            MessageBox.Show(
                ex.Message,
                "连接或初始化串口失败",
                MessageBoxButton.OK,
                MessageBoxImage.Error);
        }
    }

    private bool CanConnect()
    {
        return !_serialPortService.IsOpen
               && !string.IsNullOrWhiteSpace(SelectedPortName);
    }

    [RelayCommand]
    private void Disconnect()
    {
        _serialPortService.Close();
        RefreshConnectionState();
    }

    [RelayCommand(CanExecute = nameof(CanSend))]
    private void Send()
    {
        try
        {
            _serialPortService.SendText(SendText);
        }
        catch (Exception ex)
        {
            MessageBox.Show(
                ex.Message,
                "发送失败",
                MessageBoxButton.OK,
                MessageBoxImage.Error);
        }
    }

    [RelayCommand(CanExecute = nameof(CanSendProtocolCommand))]
    private async Task ProtocolPingAsync()
    {
        try
        {
            ParsedProtocolFrame response = await _protocolClient.PingAsync();

            _serialLogService.Add(
                SerialLogDirection.Info,
                $"协议 PING 成功：{response.Frame.RawText}");
        }
        catch (Exception ex)
        {
            MessageBox.Show(
                ex.Message,
                "协议 PING 失败",
                MessageBoxButton.OK,
                MessageBoxImage.Error);
        }
    }

    [RelayCommand(CanExecute = nameof(CanSendProtocolCommand))]
    private async Task ProtocolGetStatusAsync()
    {
        try
        {
            ParsedProtocolFrame response = await _protocolClient.GetStatusAsync();

            _serialLogService.Add(
                SerialLogDirection.Info,
                $"GET STATUS 成功：{response.DisplayText}");
        }
        catch (Exception ex)
        {
            MessageBox.Show(
                ex.Message,
                "GET STATUS 失败",
                MessageBoxButton.OK,
                MessageBoxImage.Error);
        }
    }

    private bool CanSend()
    {
        return _serialPortService.IsOpen
               && !string.IsNullOrEmpty(SendText);
    }

    private bool CanSendProtocolCommand()
    {
        return _serialPortService.IsOpen;
    }

    private void RefreshConnectionState()
    {
        IsConnected = _serialPortService.IsOpen;

        ConnectionText = IsConnected
            ? $"已连接：{_serialPortService.CurrentPortName}"
            : "未连接";

        ConnectCommand.NotifyCanExecuteChanged();
        SendCommand.NotifyCanExecuteChanged();
        ProtocolPingCommand.NotifyCanExecuteChanged();
        ProtocolGetStatusCommand.NotifyCanExecuteChanged();
    }

    private static void RunOnUiThread(Action action)
    {
        Application.Current.Dispatcher.Invoke(action);
    }
    
    private async Task InitializeDeviceAfterConnectAsync()
    {
        try
        {
            _serialLogService.Add(
                SerialLogDirection.Info,
                "开始连接后安全初始化...");

            await _protocolClient.PingAsync();
            await _protocolClient.GetInfoAsync();
            await _protocolClient.GetConfigAsync();

            await _protocolClient.SetAsync("BUZZER", 0);
            await _protocolClient.ActAsync("CLEAR_ALARM");
            await _protocolClient.SetAsync("AUTO_UPLOAD", 1);

            await _protocolClient.GetStatusAsync();
            await _protocolClient.GetConfigAsync();

            _serialLogService.Add(
                SerialLogDirection.Info,
                "连接后安全初始化完成：BUZZER=0，AUTO_UPLOAD=1。");
        }
        catch (Exception ex)
        {
            _serialLogService.Add(
                SerialLogDirection.Error,
                $"连接后安全初始化失败：{ex.Message}");

            MessageBox.Show(
                $"串口已经连接，但自动初始化失败：{ex.Message}",
                "初始化失败",
                MessageBoxButton.OK,
                MessageBoxImage.Warning);
        }
    }
    
}