namespace MultiSensorUpper.Protocol;

public sealed class ParsedProtocolFrame
{
    public required ProtocolFrame Frame { get; init; }

    public required ProtocolMessageKind Kind { get; init; }

    public required string Name { get; init; }

    public required IReadOnlyList<string> Fields { get; init; }

    public object? Data { get; init; }

    public string DisplayText { get; init; } = string.Empty;

    public bool IsError => Kind == ProtocolMessageKind.Error;
}