using MultiSensorUpper.Models;

namespace MultiSensorUpper.Services;

public interface IDeviceStateService
{
    event EventHandler<DeviceInfo>? InfoUpdated;

    event EventHandler<DeviceStatus>? StatusUpdated;

    event EventHandler<DeviceConfig>? ConfigUpdated;

    event EventHandler<CommStats>? StatsUpdated;

    event EventHandler<SelfTestResult>? SelfTestUpdated;

    event EventHandler<TelemetryData>? TelemetryUpdated;

    event EventHandler<DeviceEvent>? DeviceEventReceived;

    event EventHandler<int>? AlarmMaskUpdated;

    DeviceInfo? LatestInfo { get; }

    DeviceStatus? LatestStatus { get; }

    DeviceConfig? LatestConfig { get; }

    CommStats? LatestStats { get; }

    SelfTestResult? LatestSelfTest { get; }

    TelemetryData? LatestTelemetry { get; }

    int CurrentAlarmMask { get; }

    IReadOnlyList<TelemetryData> TelemetrySnapshot();

    IReadOnlyList<DeviceEvent> EventSnapshot();

    void ClearHistory();
}