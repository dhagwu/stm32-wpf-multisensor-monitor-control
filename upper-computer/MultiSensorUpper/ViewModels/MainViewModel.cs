using System.Collections.ObjectModel;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using MultiSensorUpper.Models;
using MultiSensorUpper.Services;

namespace MultiSensorUpper.ViewModels;

public partial class MainViewModel : ViewModelBase
{
    private readonly IServiceProvider _serviceProvider;
    private readonly ISerialPortService _serialPortService;

    [ObservableProperty]
    private AppStatus _status = AppStatus.Disconnected;

    [ObservableProperty]
    private string _statusText = "未连接";

    [ObservableProperty]
    private NavigationItem? _selectedNavigationItem;

    [ObservableProperty]
    private object? _currentPageViewModel;

    public ObservableCollection<NavigationItem> NavigationItems { get; } =
    [
        new NavigationItem
        {
            Page = AppPage.SerialConnection,
            Title = "串口连接",
            Description = "扫描、连接、断开 COM 口"
        },
        new NavigationItem
        {
            Page = AppPage.Dashboard,
            Title = "实时仪表盘",
            Description = "显示设备状态和实时数据"
        },
        new NavigationItem
        {
            Page = AppPage.AlarmCenter,
            Title = "报警中心",
            Description = "显示 alarm_mask 和事件"
        },
        new NavigationItem
        {
            Page = AppPage.ControlPanel,
            Title = "手动控制",
            Description = "LED、蜂鸣器、模式切换"
        },
        new NavigationItem
        {
            Page = AppPage.Config,
            Title = "参数配置",
            Description = "阈值和上传周期配置"
        },
        new NavigationItem
        {
            Page = AppPage.SelfTest,
            Title = "自检",
            Description = "执行 SELF_TEST 并显示结果"
        },
        new NavigationItem
        {
            Page = AppPage.SerialLog,
            Title = "串口日志",
            Description = "显示 TX/RX 原始帧"
        },
        new NavigationItem
        {
            Page = AppPage.Report,
            Title = "测试报告",
            Description = "生成 Markdown 测试报告"
        }
    ];

    public MainViewModel(
        IServiceProvider serviceProvider,
        ISerialPortService serialPortService,
        IDeviceStateService deviceStateService)
    {
        _serviceProvider = serviceProvider;
        _serialPortService = serialPortService;

        _ = deviceStateService;

        _serialPortService.ConnectionChanged += (_, _) =>
        {
            RefreshConnectionStatus();
        };

        RefreshConnectionStatus();

        SelectedNavigationItem = NavigationItems[0];
        NavigateTo(SelectedNavigationItem.Page);
    }

    partial void OnSelectedNavigationItemChanged(NavigationItem? value)
    {
        if (value is null)
        {
            return;
        }

        NavigateTo(value.Page);
    }

    [RelayCommand]
    private void Navigate(AppPage page)
    {
        NavigateTo(page);
    }

    private void NavigateTo(AppPage page)
    {
        CurrentPageViewModel = page switch
        {
            AppPage.SerialConnection => _serviceProvider.GetService(
                typeof(Pages.SerialConnectionViewModel)),

            AppPage.Dashboard => _serviceProvider.GetService(
                typeof(Pages.DashboardViewModel)),

            AppPage.AlarmCenter => _serviceProvider.GetService(
                typeof(Pages.AlarmCenterViewModel)),

            AppPage.ControlPanel => _serviceProvider.GetService(
                typeof(Pages.ControlPanelViewModel)),

            AppPage.Config => _serviceProvider.GetService(
                typeof(Pages.ConfigViewModel)),

            AppPage.SelfTest => _serviceProvider.GetService(
                typeof(Pages.SelfTestViewModel)),

            AppPage.SerialLog => _serviceProvider.GetService(
                typeof(Pages.SerialLogViewModel)),

            AppPage.Report => _serviceProvider.GetService(
                typeof(Pages.ReportViewModel)),

            _ => null
        };
    }

    private void RefreshConnectionStatus()
    {
        if (_serialPortService.IsOpen)
        {
            Status = AppStatus.Connected;
            StatusText = $"已连接：{_serialPortService.CurrentPortName}";
        }
        else
        {
            Status = AppStatus.Disconnected;
            StatusText = "未连接";
        }
    }
}