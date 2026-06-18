using System.Text;
using System.Text.Encodings.Web;
using System.Text.Json;
using MultiSensorUpper.Models;
using System.IO;

namespace MultiSensorUpper.Services;

public sealed class DataRecordService : IDataRecordService
{
    private readonly List<TelemetryRecord> _records = [];
    private readonly object _lock = new();

    public DataRecordService(IDeviceStateService deviceStateService)
    {
        deviceStateService.TelemetryUpdated += OnTelemetryUpdated;
    }

    public event EventHandler<TelemetryRecord>? RecordAdded;

    public event EventHandler? StateChanged;

    public bool IsRecording { get; private set; }

    public DateTime? StartedAt { get; private set; }

    public DateTime? StoppedAt { get; private set; }

    public int RecordCount
    {
        get
        {
            lock (_lock)
            {
                return _records.Count;
            }
        }
    }

    public void Start()
    {
        IsRecording = true;
        StartedAt = DateTime.Now;
        StoppedAt = null;

        StateChanged?.Invoke(this, EventArgs.Empty);
    }

    public void Stop()
    {
        IsRecording = false;
        StoppedAt = DateTime.Now;

        StateChanged?.Invoke(this, EventArgs.Empty);
    }

    public void Clear()
    {
        lock (_lock)
        {
            _records.Clear();
        }

        StateChanged?.Invoke(this, EventArgs.Empty);
    }

    public IReadOnlyList<TelemetryRecord> Snapshot()
    {
        lock (_lock)
        {
            return _records.ToList();
        }
    }

    public DataRecordSummary GetSummary()
    {
        return new DataRecordSummary
        {
            IsRecording = IsRecording,
            RecordCount = RecordCount,
            StartedAt = StartedAt,
            StoppedAt = StoppedAt
        };
    }

    public void ExportCsv(string filePath)
    {
        IReadOnlyList<TelemetryRecord> snapshot = Snapshot();

        StringBuilder builder = new();

        builder.AppendLine(
            "RecordedAt,Sequence,UptimeMs,Mode,SensorStatusMask,AlarmMask,TemperatureC,PotRaw,PotPercent,AccXMg,AccYMg,AccZMg,GyroXDps,GyroYDps,GyroZDps,RollDegree,PitchDegree,VibrationMg,KeyMask,LedMask,BuzzerState");

        foreach (TelemetryRecord record in snapshot)
        {
            TelemetryData data = record.Data;

            builder.Append(record.RecordedAt.ToString("yyyy-MM-dd HH:mm:ss.fff"));
            builder.Append(',');
            builder.Append(data.Sequence);
            builder.Append(',');
            builder.Append(data.UptimeMs);
            builder.Append(',');
            builder.Append(data.Mode);
            builder.Append(',');
            builder.Append(data.SensorStatusMask);
            builder.Append(',');
            builder.Append(data.AlarmMask);
            builder.Append(',');
            builder.Append(data.TemperatureC.ToString("F2"));
            builder.Append(',');
            builder.Append(data.PotRaw);
            builder.Append(',');
            builder.Append(data.PotPercent.ToString("F1"));
            builder.Append(',');
            builder.Append(data.AccXMg);
            builder.Append(',');
            builder.Append(data.AccYMg);
            builder.Append(',');
            builder.Append(data.AccZMg);
            builder.Append(',');
            builder.Append(data.GyroXDps.ToString("F2"));
            builder.Append(',');
            builder.Append(data.GyroYDps.ToString("F2"));
            builder.Append(',');
            builder.Append(data.GyroZDps.ToString("F2"));
            builder.Append(',');
            builder.Append(data.RollDegree.ToString("F2"));
            builder.Append(',');
            builder.Append(data.PitchDegree.ToString("F2"));
            builder.Append(',');
            builder.Append(data.VibrationMg);
            builder.Append(',');
            builder.Append(data.KeyMask);
            builder.Append(',');
            builder.Append(data.LedMask);
            builder.Append(',');
            builder.Append(data.BuzzerState);
            builder.AppendLine();
        }

        File.WriteAllText(filePath, builder.ToString(), Encoding.UTF8);
    }

    public void ExportJson(string filePath)
    {
        IReadOnlyList<TelemetryRecord> snapshot = Snapshot();

        var exportItems = snapshot.Select(record => new
        {
            recordedAt = record.RecordedAt,
            record.Data.Sequence,
            record.Data.UptimeMs,
            record.Data.Mode,
            ModeText = record.Data.ModeText,
            record.Data.SensorStatusMask,
            record.Data.AlarmMask,
            AlarmItems = record.Data.AlarmItems,
            record.Data.TemperatureC,
            record.Data.PotRaw,
            record.Data.PotPercent,
            record.Data.AccXMg,
            record.Data.AccYMg,
            record.Data.AccZMg,
            record.Data.GyroXDps,
            record.Data.GyroYDps,
            record.Data.GyroZDps,
            record.Data.RollDegree,
            record.Data.PitchDegree,
            record.Data.VibrationMg,
            record.Data.KeyMask,
            record.Data.LedMask,
            record.Data.BuzzerState
        });

        JsonSerializerOptions options = new()
        {
            WriteIndented = true,
            Encoder = JavaScriptEncoder.UnsafeRelaxedJsonEscaping
        };

        string json = JsonSerializer.Serialize(exportItems, options);

        File.WriteAllText(filePath, json, Encoding.UTF8);
    }

    private void OnTelemetryUpdated(object? sender, TelemetryData telemetry)
    {
        if (!IsRecording)
        {
            return;
        }

        TelemetryRecord record = new()
        {
            Data = telemetry,
            RecordedAt = DateTime.Now
        };

        lock (_lock)
        {
            _records.Add(record);
        }

        RecordAdded?.Invoke(this, record);
        StateChanged?.Invoke(this, EventArgs.Empty);
    }
}