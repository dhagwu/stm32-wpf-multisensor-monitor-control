using MultiSensorUpper.Protocol;

namespace MultiSensorUpper.Services;

public interface IProtocolClient
{
    event EventHandler<ProtocolFrame>? FrameReceived;

    event EventHandler<ParsedProtocolFrame>? ParsedFrameReceived;

    void SendPayload(string payload);

    Task<ParsedProtocolFrame> SendRequestAsync(
        string payload,
        Func<ParsedProtocolFrame, bool> responseMatcher,
        TimeSpan? timeout = null,
        CancellationToken cancellationToken = default);

    Task<ParsedProtocolFrame> PingAsync(CancellationToken cancellationToken = default);

    Task<ParsedProtocolFrame> GetInfoAsync(CancellationToken cancellationToken = default);

    Task<ParsedProtocolFrame> GetStatusAsync(CancellationToken cancellationToken = default);

    Task<ParsedProtocolFrame> GetConfigAsync(CancellationToken cancellationToken = default);

    Task<ParsedProtocolFrame> GetStatsAsync(CancellationToken cancellationToken = default);

    Task<ParsedProtocolFrame> GetSelfTestAsync(CancellationToken cancellationToken = default);

    Task<ParsedProtocolFrame> SetAsync(
        string name,
        int value,
        CancellationToken cancellationToken = default);

    Task<ParsedProtocolFrame> ModeAsync(
        int mode,
        CancellationToken cancellationToken = default);

    Task<ParsedProtocolFrame> DoAsync(params string[] args);

    Task<ParsedProtocolFrame> ActAsync(
        string action,
        CancellationToken cancellationToken = default);
}