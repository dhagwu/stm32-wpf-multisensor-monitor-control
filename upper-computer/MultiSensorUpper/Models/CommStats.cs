namespace MultiSensorUpper.Models;

public sealed class CommStats
{
    public int RxBytes { get; init; }

    public int TxBytes { get; init; }

    public int RxFrames { get; init; }

    public int TxFrames { get; init; }

    public int ParsedFrames { get; init; }

    public int DroppedFrames { get; init; }

    public int FormatErrors { get; init; }

    public int UnknownCommands { get; init; }

    public int LastRxTimeMs { get; init; }
}