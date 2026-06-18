namespace MultiSensorUpper.Models;

public sealed class TelemetryData
{
    public int Sequence { get; init; }

    public int UptimeMs { get; init; }

    public int Mode { get; init; }

    public int SensorStatusMask { get; init; }

    public int AlarmMask { get; init; }

    public int TemperatureX100 { get; init; }

    public int PotRaw { get; init; }

    public int PotPermille { get; init; }

    public int AccXMg { get; init; }

    public int AccYMg { get; init; }

    public int AccZMg { get; init; }

    public int GyroXDpsX100 { get; init; }

    public int GyroYDpsX100 { get; init; }

    public int GyroZDpsX100 { get; init; }

    public int RollX100 { get; init; }

    public int PitchX100 { get; init; }

    public int VibrationMg { get; init; }

    public int KeyMask { get; init; }

    public int LedMask { get; init; }

    public int BuzzerState { get; init; }

    public double TemperatureC => TemperatureX100 / 100.0;

    public double PotPercent => PotPermille / 10.0;

    public double GyroXDps => GyroXDpsX100 / 100.0;

    public double GyroYDps => GyroYDpsX100 / 100.0;

    public double GyroZDps => GyroZDpsX100 / 100.0;

    public double RollDegree => RollX100 / 100.0;

    public double PitchDegree => PitchX100 / 100.0;

    public string ModeText => DeviceMaskHelper.GetModeText(Mode);

    public IReadOnlyList<string> AlarmItems =>
        DeviceMaskHelper.GetAlarmItems(AlarmMask);
}