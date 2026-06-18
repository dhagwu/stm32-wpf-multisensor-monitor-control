namespace MultiSensorUpper.Protocol;

public enum ProtocolMessageKind
{
    Unknown,
    Ack,
    Error,
    Info,
    Status,
    Config,
    Stats,
    SelfTest,
    Telemetry,
    Event
}