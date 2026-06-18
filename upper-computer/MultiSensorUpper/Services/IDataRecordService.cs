using MultiSensorUpper.Models;

namespace MultiSensorUpper.Services;

public interface IDataRecordService
{
    event EventHandler<TelemetryRecord>? RecordAdded;

    event EventHandler? StateChanged;

    bool IsRecording { get; }

    DateTime? StartedAt { get; }

    DateTime? StoppedAt { get; }

    int RecordCount { get; }

    void Start();

    void Stop();

    void Clear();

    IReadOnlyList<TelemetryRecord> Snapshot();

    DataRecordSummary GetSummary();

    void ExportCsv(string filePath);

    void ExportJson(string filePath);
}