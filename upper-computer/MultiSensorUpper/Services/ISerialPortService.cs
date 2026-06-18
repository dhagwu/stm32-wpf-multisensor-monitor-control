namespace MultiSensorUpper.Services;

public interface ISerialPortService
{
    event EventHandler<string>? RawDataReceived;

    event EventHandler? ConnectionChanged;

    bool IsOpen { get; }

    string? CurrentPortName { get; }

    IReadOnlyList<string> GetAvailablePortNames();

    void Open(string portName, int baudRate);

    void Close();

    void SendText(string text);
}