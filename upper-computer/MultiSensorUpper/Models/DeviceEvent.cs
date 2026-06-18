namespace MultiSensorUpper.Models;

public sealed class DeviceEvent
{
    public int TimestampMs { get; init; }

    public required string EventType { get; init; }

    public required string EventCode { get; init; }

    public required string Value { get; init; }
}