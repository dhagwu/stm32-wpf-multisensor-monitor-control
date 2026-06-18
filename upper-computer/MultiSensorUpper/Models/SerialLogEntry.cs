namespace MultiSensorUpper.Models;

public sealed class SerialLogEntry
{
    public DateTime Timestamp { get; init; } = DateTime.Now;

    public SerialLogDirection Direction { get; init; }

    public required string Text { get; init; }

    public string TimeText => Timestamp.ToString("HH:mm:ss.fff");

    public string DirectionText => Direction switch
    {
        SerialLogDirection.Tx => "TX",
        SerialLogDirection.Rx => "RX",
        SerialLogDirection.Info => "INFO",
        SerialLogDirection.Error => "ERROR",
        _ => Direction.ToString()
    };
}