using System.Collections.ObjectModel;
using System.Windows;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using Microsoft.Win32;
using MultiSensorUpper.Models;
using MultiSensorUpper.Services;

namespace MultiSensorUpper.ViewModels.Pages;

public sealed partial class ReportViewModel : ViewModels.ViewModelBase
{
    private readonly IDataRecordService _dataRecordService;
    private readonly IReportService _reportService;
    private readonly IProtocolClient _protocolClient;
    private readonly IFinalCheckService _finalCheckService;

    [ObservableProperty]
    private bool _isRecording;

    [ObservableProperty]
    private int _recordCount;

    [ObservableProperty]
    private string _startedAtText = "-";

    [ObservableProperty]
    private string _stoppedAtText = "-";

    [ObservableProperty]
    private string _lastOperationText = "暂无";

    [ObservableProperty]
    private string _reportPreview = "点击“生成预览”查看 Markdown 测试报告。";
    
    [ObservableProperty]
    private string _finalCheckSummaryText = "尚未执行最终验收";

    public ObservableCollection<TelemetryRecord> RecentRecords { get; } = [];
    public ObservableCollection<DiagnosticItem> FinalCheckItems { get; } = [];

    public ReportViewModel(
        IDataRecordService dataRecordService,
        IReportService reportService,
        IProtocolClient protocolClient,
        IFinalCheckService finalCheckService)
    {
        _dataRecordService = dataRecordService;
        _reportService = reportService;
        _protocolClient = protocolClient;
        _finalCheckService = finalCheckService;

        _dataRecordService.RecordAdded += (_, record) =>
        {
            Application.Current.Dispatcher.BeginInvoke(() =>
            {
                RecentRecords.Insert(0, record);

                if (RecentRecords.Count > 100)
                {
                    RecentRecords.RemoveAt(RecentRecords.Count - 1);
                }

                RefreshSummary();
            });
        };

        _dataRecordService.StateChanged += (_, _) =>
        {
            Application.Current.Dispatcher.BeginInvoke(RefreshSummary);
        };

        foreach (TelemetryRecord item in _dataRecordService.Snapshot().Reverse().Take(100))
        {
            RecentRecords.Add(item);
        }

        RefreshSummary();
    }

    [RelayCommand]
    private void StartRecord()
    {
        _dataRecordService.Start();

        LastOperationText = $"开始记录：{DateTime.Now:HH:mm:ss}";
        RefreshSummary();
    }

    [RelayCommand]
    private void StopRecord()
    {
        _dataRecordService.Stop();

        LastOperationText = $"停止记录：{DateTime.Now:HH:mm:ss}";
        RefreshSummary();
    }

    [RelayCommand]
    private void ClearRecord()
    {
        MessageBoxResult result = MessageBox.Show(
            "确定要清空当前记录的数据吗？",
            "确认清空",
            MessageBoxButton.YesNo,
            MessageBoxImage.Question);

        if (result != MessageBoxResult.Yes)
        {
            return;
        }

        _dataRecordService.Clear();
        RecentRecords.Clear();

        LastOperationText = "记录数据已清空";
        RefreshSummary();
    }

    [RelayCommand]
    private void ExportCsv()
    {
        SaveFileDialog dialog = new()
        {
            Title = "导出遥测数据 CSV",
            Filter = "CSV 文件 (*.csv)|*.csv",
            FileName = $"telemetry_{DateTime.Now:yyyyMMdd_HHmmss}.csv"
        };

        if (dialog.ShowDialog() != true)
        {
            return;
        }

        try
        {
            _dataRecordService.ExportCsv(dialog.FileName);
            LastOperationText = $"CSV 导出成功：{dialog.FileName}";
        }
        catch (Exception ex)
        {
            ShowError("CSV 导出失败", ex);
        }
    }

    [RelayCommand]
    private void ExportJson()
    {
        SaveFileDialog dialog = new()
        {
            Title = "导出遥测数据 JSON",
            Filter = "JSON 文件 (*.json)|*.json",
            FileName = $"telemetry_{DateTime.Now:yyyyMMdd_HHmmss}.json"
        };

        if (dialog.ShowDialog() != true)
        {
            return;
        }

        try
        {
            _dataRecordService.ExportJson(dialog.FileName);
            LastOperationText = $"JSON 导出成功：{dialog.FileName}";
        }
        catch (Exception ex)
        {
            ShowError("JSON 导出失败", ex);
        }
    }

    [RelayCommand]
    private void ExportSerialLog()
    {
        SaveFileDialog dialog = new()
        {
            Title = "导出串口日志",
            Filter = "文本文件 (*.txt)|*.txt",
            FileName = $"serial_log_{DateTime.Now:yyyyMMdd_HHmmss}.txt"
        };

        if (dialog.ShowDialog() != true)
        {
            return;
        }

        try
        {
            _reportService.ExportSerialLog(dialog.FileName);
            LastOperationText = $"串口日志导出成功：{dialog.FileName}";
        }
        catch (Exception ex)
        {
            ShowError("串口日志导出失败", ex);
        }
    }

    [RelayCommand]
    private async Task GeneratePreviewAsync()
    {
        try
        {
            await RefreshDeviceSnapshotAsync();

            ReportPreview = _reportService.GenerateMarkdownReport();
            LastOperationText = "Markdown 报告预览已生成";
        }
        catch (Exception ex)
        {
            ShowError("生成报告预览失败", ex);
        }
    }

    [RelayCommand]
    private async Task SaveMarkdownReportAsync()
    {
        SaveFileDialog dialog = new()
        {
            Title = "保存 Markdown 测试报告",
            Filter = "Markdown 文件 (*.md)|*.md",
            FileName = $"stm32_test_report_{DateTime.Now:yyyyMMdd_HHmmss}.md"
        };

        if (dialog.ShowDialog() != true)
        {
            return;
        }

        try
        {
            await RefreshDeviceSnapshotAsync();

            _reportService.SaveMarkdownReport(dialog.FileName);
            ReportPreview = _reportService.GenerateMarkdownReport();

            LastOperationText = $"Markdown 报告保存成功：{dialog.FileName}";
        }
        catch (Exception ex)
        {
            ShowError("保存 Markdown 报告失败", ex);
        }
    }
    
    [RelayCommand]
    private async Task RunFinalCheckAsync()
    {
        try
        {
            FinalCheckItems.Clear();

            IReadOnlyList<DiagnosticItem> items =
                await _finalCheckService.RunFinalCheckAsync(runSelfTest: false);

            foreach (DiagnosticItem item in items)
            {
                FinalCheckItems.Add(item);
            }

            UpdateFinalCheckSummary(items);

            LastOperationText = "最终验收检查完成";
        }
        catch (Exception ex)
        {
            ShowError("最终验收检查失败", ex);
        }
    }

    [RelayCommand]
    private async Task RunFullFinalCheckAsync()
    {
        MessageBoxResult result = MessageBox.Show(
            "完整最终验收会执行 SELF_TEST，蜂鸣器会短暂响起。是否继续？",
            "执行完整最终验收",
            MessageBoxButton.YesNo,
            MessageBoxImage.Question);

        if (result != MessageBoxResult.Yes)
        {
            return;
        }

        try
        {
            FinalCheckItems.Clear();

            IReadOnlyList<DiagnosticItem> items =
                await _finalCheckService.RunFinalCheckAsync(runSelfTest: true);

            foreach (DiagnosticItem item in items)
            {
                FinalCheckItems.Add(item);
            }

            UpdateFinalCheckSummary(items);

            LastOperationText = "完整最终验收完成";
        }
        catch (Exception ex)
        {
            ShowError("完整最终验收失败", ex);
        }
    }

    private void UpdateFinalCheckSummary(IReadOnlyList<DiagnosticItem> items)
    {
        int passCount = items.Count(x => x.Severity == DiagnosticSeverity.Pass);
        int warningCount = items.Count(x => x.Severity == DiagnosticSeverity.Warning);
        int failCount = items.Count(x => x.Severity == DiagnosticSeverity.Fail);

        FinalCheckSummaryText =
            $"通过 {passCount} 项，警告 {warningCount} 项，失败 {failCount} 项";
    }

    private async Task RefreshDeviceSnapshotAsync()
    {
        try
        {
            await _protocolClient.GetInfoAsync();
        }
        catch
        {
        }

        try
        {
            await _protocolClient.GetStatusAsync();
        }
        catch
        {
        }

        try
        {
            await _protocolClient.GetConfigAsync();
        }
        catch
        {
        }

        try
        {
            await _protocolClient.GetStatsAsync();
        }
        catch
        {
        }

        try
        {
            await _protocolClient.GetSelfTestAsync();
        }
        catch
        {
            // 下位机如果不支持 GET SELFTEST 或尚无结果，不影响报告生成
        }
    }

    private void RefreshSummary()
    {
        DataRecordSummary summary = _dataRecordService.GetSummary();

        IsRecording = summary.IsRecording;
        RecordCount = summary.RecordCount;
        StartedAtText = summary.StartedAtText;
        StoppedAtText = summary.StoppedAtText;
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