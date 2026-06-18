namespace MultiSensorUpper.Protocol;

public sealed class ProtocolFrame
{
    public required string RawText { get; init; }

    public required string Payload { get; init; }

    public DateTime ReceivedAt { get; init; } = DateTime.Now;
}