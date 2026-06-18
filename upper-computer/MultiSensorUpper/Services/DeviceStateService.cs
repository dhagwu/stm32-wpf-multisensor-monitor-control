using MultiSensorUpper.Models;
using MultiSensorUpper.Protocol;

namespace MultiSensorUpper.Services;

public sealed class DeviceStateService : IDeviceStateService
{
    private const int MaxTelemetryCount = 1000;
    private const int MaxEventCount = 300;

    private readonly List<TelemetryData> _telemetryHistory = [];
    private readonly List<DeviceEvent> _eventHistory = [];
    private readonly object _lock = new();

    public DeviceStateService(IProtocolClient protocolClient)
    {
        protocolClient.ParsedFrameReceived += OnParsedFrameReceived;
    }

    public event EventHandler<DeviceInfo>? InfoUpdated;

    public event EventHandler<DeviceStatus>? StatusUpdated;

    public event EventHandler<DeviceConfig>? ConfigUpdated;

    public event EventHandler<CommStats>? StatsUpdated;

    public event EventHandler<TelemetryData>? TelemetryUpdated;

    public event EventHandler<DeviceEvent>? DeviceEventReceived;

    public event EventHandler<int>? AlarmMaskUpdated;
    
    public event EventHandler<SelfTestResult>? SelfTestUpdated;

    public SelfTestResult? LatestSelfTest { get; private set; }

    public DeviceInfo? LatestInfo { get; private set; }

    public DeviceStatus? LatestStatus { get; private set; }

    public DeviceConfig? LatestConfig { get; private set; }

    public CommStats? LatestStats { get; private set; }

    public TelemetryData? LatestTelemetry { get; private set; }

    public int CurrentAlarmMask { get; private set; }

    public IReadOnlyList<TelemetryData> TelemetrySnapshot()
    {
        lock (_lock)
        {
            return _telemetryHistory.ToList();
        }
    }

    public IReadOnlyList<DeviceEvent> EventSnapshot()
    {
        lock (_lock)
        {
            return _eventHistory.ToList();
        }
    }

    public void ClearHistory()
    {
        lock (_lock)
        {
            _telemetryHistory.Clear();
            _eventHistory.Clear();
        }
    }

    private void OnParsedFrameReceived(object? sender, ParsedProtocolFrame parsedFrame)
    {
        switch (parsedFrame.Data)
        {
            case DeviceInfo info:
                LatestInfo = info;
                InfoUpdated?.Invoke(this, info);
                break;

            case DeviceStatus status:
                LatestStatus = status;
                SetAlarmMask(status.AlarmMask);
                StatusUpdated?.Invoke(this, status);
                break;

            case DeviceConfig config:
                LatestConfig = config;
                ConfigUpdated?.Invoke(this, config);
                break;

            case CommStats stats:
                LatestStats = stats;
                StatsUpdated?.Invoke(this, stats);
                break;

            case TelemetryData telemetry:
                LatestTelemetry = telemetry;

                lock (_lock)
                {
                    _telemetryHistory.Add(telemetry);

                    if (_telemetryHistory.Count > MaxTelemetryCount)
                    {
                        _telemetryHistory.RemoveAt(0);
                    }
                }

                SetAlarmMask(telemetry.AlarmMask);
                TelemetryUpdated?.Invoke(this, telemetry);
                break;

            case DeviceEvent deviceEvent:
                lock (_lock)
                {
                    _eventHistory.Add(deviceEvent);

                    if (_eventHistory.Count > MaxEventCount)
                    {
                        _eventHistory.RemoveAt(0);
                    }
                }

                DeviceEventReceived?.Invoke(this, deviceEvent);
                break;
            
            case SelfTestResult selfTest:
                LatestSelfTest = selfTest;
                SelfTestUpdated?.Invoke(this, selfTest);
                break;
        }
    }

    private void SetAlarmMask(int alarmMask)
    {
        CurrentAlarmMask = alarmMask;
        AlarmMaskUpdated?.Invoke(this, alarmMask);
    }
}