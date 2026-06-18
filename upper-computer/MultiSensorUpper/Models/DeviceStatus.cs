namespace MultiSensorUpper.Models;

public sealed class DeviceStatus
{
    public int Mode { get; init; }

    public int SensorStatusMask { get; init; }

    public int AlarmMask { get; init; }

    public string ModeText => DeviceMaskHelper.GetModeText(Mode);

    public IReadOnlyList<string> SensorStatusItems =>
        DeviceMaskHelper.GetSensorStatusItems(SensorStatusMask);

    public IReadOnlyList<string> AlarmItems =>
        DeviceMaskHelper.GetAlarmItems(AlarmMask);
}