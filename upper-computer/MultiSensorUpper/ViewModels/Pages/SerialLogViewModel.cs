using System.Collections.ObjectModel;
using System.Windows;
using CommunityToolkit.Mvvm.Input;
using MultiSensorUpper.Models;
using MultiSensorUpper.Services;

namespace MultiSensorUpper.ViewModels.Pages;

public sealed partial class SerialLogViewModel : ViewModels.ViewModelBase
{
    private readonly ISerialLogService _serialLogService;

    public ObservableCollection<SerialLogEntry> Logs { get; } = [];

    public SerialLogViewModel(ISerialLogService serialLogService)
    {
        _serialLogService = serialLogService;

        foreach (SerialLogEntry entry in _serialLogService.Snapshot())
        {
            Logs.Add(entry);
        }

        _serialLogService.LogAdded += (_, entry) =>
        {
            Application.Current.Dispatcher.Invoke(() =>
            {
                Logs.Add(entry);
            });
        };
    }

    [RelayCommand]
    private void Clear()
    {
        _serialLogService.Clear();
        Logs.Clear();
    }
}