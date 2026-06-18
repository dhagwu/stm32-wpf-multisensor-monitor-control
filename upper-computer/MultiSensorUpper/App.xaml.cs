using System.Windows;
using Microsoft.Extensions.DependencyInjection;
using Microsoft.Extensions.Hosting;
using MultiSensorUpper.ViewModels;
using MultiSensorUpper.ViewModels.Pages;
using MultiSensorUpper.Services;
using MultiSensorUpper.Protocol;

namespace MultiSensorUpper;

public partial class App : Application
{
    private IHost? _host;

    protected override async void OnStartup(StartupEventArgs e)
    {
        base.OnStartup(e);

        _host = Host.CreateDefaultBuilder()
            .ConfigureServices(ConfigureServices)
            .Build();

        await _host.StartAsync();

        MainWindow mainWindow = _host.Services.GetRequiredService<MainWindow>();
        mainWindow.Show();
    }

    protected override async void OnExit(ExitEventArgs e)
    {
        try
        {
            if (_host is not null)
            {
                ISerialPortService serialPortService =
                    _host.Services.GetRequiredService<ISerialPortService>();

                IProtocolClient protocolClient =
                    _host.Services.GetRequiredService<IProtocolClient>();

                if (serialPortService.IsOpen)
                {
                    try
                    {
                        await protocolClient.SetAsync("BUZZER", 0);
                    }
                    catch
                    {
                    }

                    try
                    {
                        await protocolClient.ModeAsync(0);
                    }
                    catch
                    {
                    }

                    serialPortService.Close();
                }
            }
        }
        catch
        {
        }

        if (_host is not null)
        {
            await _host.StopAsync();
            _host.Dispose();
        }

        base.OnExit(e);
    }

    private static void ConfigureServices(IServiceCollection services)
    {
        services.AddSingleton<MainWindow>();

        services.AddSingleton<MainViewModel>();

        services.AddSingleton<SerialConnectionViewModel>();
        services.AddSingleton<DashboardViewModel>();
        services.AddSingleton<AlarmCenterViewModel>();
        services.AddSingleton<ControlPanelViewModel>();
        services.AddSingleton<ConfigViewModel>();
        services.AddSingleton<SelfTestViewModel>();
        services.AddSingleton<SerialLogViewModel>();
        services.AddSingleton<ReportViewModel>();
        services.AddSingleton<ISerialLogService, SerialLogService>();
        services.AddSingleton<ISerialPortService, SerialPortService>();
        services.AddSingleton<SerialFrameExtractor>();
        services.AddSingleton<ProtocolParser>();
        services.AddSingleton<IProtocolClient, ProtocolClient>();
        services.AddSingleton<IDeviceStateService, DeviceStateService>();
        services.AddSingleton<IDataRecordService, DataRecordService>();
        services.AddSingleton<IReportService, ReportService>();
        services.AddSingleton<IFinalCheckService, FinalCheckService>();
    }
}