using System.Windows;
using MultiSensorUpper.ViewModels;

namespace MultiSensorUpper;

public partial class MainWindow : Window
{
    public MainWindow(MainViewModel viewModel)
    {
        InitializeComponent();

        DataContext = viewModel;
    }
}