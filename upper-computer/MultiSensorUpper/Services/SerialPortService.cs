using System.IO.Ports;
using System.Text;
using MultiSensorUpper.Models;

namespace MultiSensorUpper.Services;

public sealed class SerialPortService : ISerialPortService, IDisposable
{
    private readonly ISerialLogService _logService;
    private readonly object _lock = new();

    private SerialPort? _serialPort;

    public SerialPortService(ISerialLogService logService)
    {
        _logService = logService;
    }

    public event EventHandler<string>? RawDataReceived;

    public event EventHandler? ConnectionChanged;

    public bool IsOpen
    {
        get
        {
            lock (_lock)
            {
                return _serialPort?.IsOpen == true;
            }
        }
    }

    public string? CurrentPortName
    {
        get
        {
            lock (_lock)
            {
                return _serialPort?.PortName;
            }
        }
    }

    public IReadOnlyList<string> GetAvailablePortNames()
    {
        return SerialPort
            .GetPortNames()
            .OrderBy(GetPortSortValue)
            .ToList();
    }

    public void Open(string portName, int baudRate)
    {
        if (string.IsNullOrWhiteSpace(portName))
        {
            throw new ArgumentException("串口名不能为空。", nameof(portName));
        }

        lock (_lock)
        {
            if (_serialPort?.IsOpen == true)
            {
                throw new InvalidOperationException("串口已经打开，请先断开当前串口。");
            }

            _serialPort = new SerialPort
            {
                PortName = portName,
                BaudRate = baudRate,
                DataBits = 8,
                StopBits = StopBits.One,
                Parity = Parity.None,
                Handshake = Handshake.None,
                Encoding = Encoding.ASCII,
                ReadTimeout = 500,
                WriteTimeout = 500,
                DtrEnable = false,
                RtsEnable = false,
                NewLine = "\r\n"
            };

            _serialPort.DataReceived += OnDataReceived;
            _serialPort.Open();
        }

        _logService.Add(SerialLogDirection.Info, $"串口已连接：{portName}, {baudRate}, 8N1");
        ConnectionChanged?.Invoke(this, EventArgs.Empty);
    }

    public void Close()
    {
        SerialPort? portToClose;

        lock (_lock)
        {
            portToClose = _serialPort;
            _serialPort = null;
        }

        if (portToClose is not null)
        {
            try
            {
                portToClose.DataReceived -= OnDataReceived;

                if (portToClose.IsOpen)
                {
                    portToClose.Close();
                }

                portToClose.Dispose();

                _logService.Add(SerialLogDirection.Info, "串口已断开。");
            }
            catch (Exception ex)
            {
                _logService.Add(SerialLogDirection.Error, $"断开串口失败：{ex.Message}");
            }
        }

        ConnectionChanged?.Invoke(this, EventArgs.Empty);
    }

    public void SendText(string text)
    {
        if (string.IsNullOrEmpty(text))
        {
            return;
        }

        SerialPort? port;

        lock (_lock)
        {
            port = _serialPort;
        }

        if (port?.IsOpen != true)
        {
            throw new InvalidOperationException("串口未连接，无法发送数据。");
        }

        try
        {
            port.Write(text);
            _logService.Add(SerialLogDirection.Tx, text);
        }
        catch (Exception ex)
        {
            _logService.Add(SerialLogDirection.Error, $"发送失败：{ex.Message}");
            throw;
        }
    }

    private void OnDataReceived(object sender, SerialDataReceivedEventArgs e)
    {
        try
        {
            SerialPort port = (SerialPort)sender;

            string text = port.ReadExisting();

            if (string.IsNullOrEmpty(text))
            {
                return;
            }

            _logService.Add(SerialLogDirection.Rx, text);
            RawDataReceived?.Invoke(this, text);
        }
        catch (Exception ex)
        {
            _logService.Add(SerialLogDirection.Error, $"接收失败：{ex.Message}");
        }
    }

    private static int GetPortSortValue(string portName)
    {
        if (portName.StartsWith("COM", StringComparison.OrdinalIgnoreCase)
            && int.TryParse(portName[3..], out int value))
        {
            return value;
        }

        return int.MaxValue;
    }

    public void Dispose()
    {
        Close();
    }
}