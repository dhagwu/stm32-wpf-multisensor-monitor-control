namespace MultiSensorUpper.Models;

public sealed class DeviceConfig
{
    public int TelemetryPeriodMs { get; init; }

    public int KeyScanPeriodMs { get; init; }

    public int KeyDebounceCount { get; init; }

    public int KeyLongPressMs { get; init; }

    public int TempHighX100 { get; init; }

    public int TiltHighX100 { get; init; }

    public int VibrationHighMg { get; init; }

    public int CommTimeoutMs { get; init; }

    public bool AutoUploadEnabled { get; init; }

    public bool BuzzerEnabled { get; init; }

    public bool AlarmLatchEnabled { get; init; }

    public double TempHighC => TempHighX100 / 100.0;

    public double TiltHighDegree => TiltHighX100 / 100.0;
}