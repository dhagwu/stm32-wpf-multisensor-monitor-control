namespace MultiSensorUpper.Models;

public sealed class DataRecordSummary
{
    public bool IsRecording { get; init; }

    public int RecordCount { get; init; }

    public DateTime? StartedAt { get; init; }

    public DateTime? StoppedAt { get; init; }

    public string StartedAtText => StartedAt?.ToString("yyyy-MM-dd HH:mm:ss") ?? "-";

    public string StoppedAtText => StoppedAt?.ToString("yyyy-MM-dd HH:mm:ss") ?? "-";
}