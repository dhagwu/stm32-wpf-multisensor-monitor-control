namespace MultiSensorUpper.Models;

public sealed class TelemetryRecord
{
    public DateTime RecordedAt { get; init; } = DateTime.Now;

    public required TelemetryData Data { get; init; }

    public string TimeText => RecordedAt.ToString("yyyy-MM-dd HH:mm:ss.fff");
}