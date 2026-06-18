using MultiSensorUpper.Models;
using MultiSensorUpper.Protocol;

namespace MultiSensorUpper.Services;

public sealed class ProtocolClient : IProtocolClient
{
    private readonly ISerialPortService _serialPortService;
    private readonly ISerialLogService _serialLogService;
    private readonly SerialFrameExtractor _frameExtractor;
    private readonly ProtocolParser _parser;

    private readonly List<PendingRequest> _pendingRequests = [];
    private readonly object _pendingLock = new();
    private readonly SemaphoreSlim _sendLock = new(1, 1);

    public ProtocolClient(
        ISerialPortService serialPortService,
        ISerialLogService serialLogService,
        SerialFrameExtractor frameExtractor,
        ProtocolParser parser)
    {
        _serialPortService = serialPortService;
        _serialLogService = serialLogService;
        _frameExtractor = frameExtractor;
        _parser = parser;

        _serialPortService.RawDataReceived += OnRawDataReceived;
        _serialPortService.ConnectionChanged += OnConnectionChanged;
    }

    public event EventHandler<ProtocolFrame>? FrameReceived;

    public event EventHandler<ParsedProtocolFrame>? ParsedFrameReceived;

    public void SendPayload(string payload)
    {
        string frameText = ProtocolCommandBuilder.BuildFrame(payload);

        _serialPortService.SendText(frameText);
    }

    public async Task<ParsedProtocolFrame> SendRequestAsync(
        string payload,
        Func<ParsedProtocolFrame, bool> responseMatcher,
        TimeSpan? timeout = null,
        CancellationToken cancellationToken = default)
    {
        ArgumentNullException.ThrowIfNull(responseMatcher);

        string normalizedPayload = ProtocolCommandBuilder.NormalizePayload(payload);
        TimeSpan actualTimeout = timeout ?? TimeSpan.FromSeconds(2);

        await _sendLock.WaitAsync(cancellationToken);

        PendingRequest? pendingRequest = null;

        try
        {
            TaskCompletionSource<ParsedProtocolFrame> tcs = new(
                TaskCreationOptions.RunContinuationsAsynchronously);

            pendingRequest = new PendingRequest(responseMatcher, tcs);

            lock (_pendingLock)
            {
                _pendingRequests.Add(pendingRequest);
            }

            string frameText = ProtocolCommandBuilder.BuildFrame(normalizedPayload);

            _serialPortService.SendText(frameText);

            Task delayTask = Task.Delay(actualTimeout, cancellationToken);
            Task completedTask = await Task.WhenAny(tcs.Task, delayTask);

            if (completedTask != tcs.Task)
            {
                throw new TimeoutException($"等待下位机响应超时：{frameText}");
            }

            ParsedProtocolFrame response = await tcs.Task;

            if (response.Kind == ProtocolMessageKind.Error &&
                response.Data is ProtocolError error)
            {
                throw new InvalidOperationException(
                    $"下位机返回错误：ERR {error.Code} {error.Text}，{error.Description}");
            }

            return response;
        }
        finally
        {
            if (pendingRequest is not null)
            {
                lock (_pendingLock)
                {
                    _pendingRequests.Remove(pendingRequest);
                }
            }

            _sendLock.Release();
        }
    }

    public Task<ParsedProtocolFrame> PingAsync(
        CancellationToken cancellationToken = default)
    {
        return SendRequestAsync(
            ProtocolCommandBuilder.Ping(),
            frame => IsAck(frame, "PING"),
            TimeSpan.FromSeconds(2),
            cancellationToken);
    }

    public Task<ParsedProtocolFrame> GetInfoAsync(
        CancellationToken cancellationToken = default)
    {
        return SendRequestAsync(
            ProtocolCommandBuilder.Get("INFO"),
            frame => frame.Kind == ProtocolMessageKind.Info,
            TimeSpan.FromSeconds(2),
            cancellationToken);
    }

    public Task<ParsedProtocolFrame> GetStatusAsync(
        CancellationToken cancellationToken = default)
    {
        return SendRequestAsync(
            ProtocolCommandBuilder.Get("STATUS"),
            frame => frame.Kind == ProtocolMessageKind.Status,
            TimeSpan.FromSeconds(2),
            cancellationToken);
    }

    public Task<ParsedProtocolFrame> GetConfigAsync(
        CancellationToken cancellationToken = default)
    {
        return SendRequestAsync(
            ProtocolCommandBuilder.Get("CONFIG"),
            frame => frame.Kind == ProtocolMessageKind.Config,
            TimeSpan.FromSeconds(2),
            cancellationToken);
    }

    public Task<ParsedProtocolFrame> GetStatsAsync(
        CancellationToken cancellationToken = default)
    {
        return SendRequestAsync(
            ProtocolCommandBuilder.Get("STATS"),
            frame => frame.Kind == ProtocolMessageKind.Stats,
            TimeSpan.FromSeconds(2),
            cancellationToken);
    }

    public Task<ParsedProtocolFrame> SetAsync(
        string name,
        int value,
        CancellationToken cancellationToken = default)
    {
        return SendRequestAsync(
            ProtocolCommandBuilder.Set(name, value),
            frame => IsAck(frame, "SET", name),
            TimeSpan.FromSeconds(2),
            cancellationToken);
    }

    public Task<ParsedProtocolFrame> ModeAsync(
        int mode,
        CancellationToken cancellationToken = default)
    {
        return SendRequestAsync(
            ProtocolCommandBuilder.Mode(mode),
            frame => IsAck(frame, "MODE", mode.ToString()),
            TimeSpan.FromSeconds(2),
            cancellationToken);
    }

    public Task<ParsedProtocolFrame> DoAsync(params string[] args)
    {
        if (args.Length == 0)
        {
            throw new ArgumentException("DO 命令参数不能为空。", nameof(args));
        }

        return SendRequestAsync(
            ProtocolCommandBuilder.Do(args),
            frame => frame.Kind == ProtocolMessageKind.Ack &&
                     frame.Fields.Count >= 2 &&
                     string.Equals(frame.Fields[1], "DO", StringComparison.OrdinalIgnoreCase),
            TimeSpan.FromSeconds(2));
    }

    public Task<ParsedProtocolFrame> ActAsync(
        string action,
        CancellationToken cancellationToken = default)
    {
        TimeSpan timeout = string.Equals(action, "SELF_TEST", StringComparison.OrdinalIgnoreCase)
            ? TimeSpan.FromSeconds(2)
            : TimeSpan.FromSeconds(2);

        return SendRequestAsync(
            ProtocolCommandBuilder.Act(action),
            frame => IsAck(frame, "ACT", action),
            timeout,
            cancellationToken);
    }

    private void OnRawDataReceived(object? sender, string rawText)
    {
        IReadOnlyList<ProtocolFrame> frames = _frameExtractor.Append(rawText);

        foreach (ProtocolFrame frame in frames)
        {
            FrameReceived?.Invoke(this, frame);

            ParsedProtocolFrame parsedFrame = _parser.Parse(frame);

            TryCompletePendingRequest(parsedFrame);

            ParsedFrameReceived?.Invoke(this, parsedFrame);

            if (parsedFrame.Kind == ProtocolMessageKind.Error &&
                parsedFrame.Data is ProtocolError error)
            {
                _serialLogService.Add(
                    SerialLogDirection.Error,
                    $"协议错误：ERR {error.Code} {error.Text}，{error.Description}");
            }
        }
    }

    private void OnConnectionChanged(object? sender, EventArgs e)
    {
        if (!_serialPortService.IsOpen)
        {
            _frameExtractor.Reset();

            lock (_pendingLock)
            {
                foreach (PendingRequest request in _pendingRequests)
                {
                    request.TaskCompletionSource.TrySetException(
                        new InvalidOperationException("串口已断开。"));
                }

                _pendingRequests.Clear();
            }
        }
    }

    private void TryCompletePendingRequest(ParsedProtocolFrame parsedFrame)
    {
        PendingRequest? matchedRequest = null;

        lock (_pendingLock)
        {
            foreach (PendingRequest request in _pendingRequests)
            {
                bool isMatched = parsedFrame.Kind == ProtocolMessageKind.Error
                                 || request.ResponseMatcher(parsedFrame);

                if (isMatched)
                {
                    matchedRequest = request;
                    _pendingRequests.Remove(request);
                    break;
                }
            }
        }

        matchedRequest?.TaskCompletionSource.TrySetResult(parsedFrame);
    }

    private static bool IsAck(ParsedProtocolFrame frame, params string[] expectedAckFields)
    {
        if (frame.Kind != ProtocolMessageKind.Ack)
        {
            return false;
        }

        if (frame.Fields.Count < expectedAckFields.Length + 1)
        {
            return false;
        }

        for (int i = 0; i < expectedAckFields.Length; i++)
        {
            string actual = frame.Fields[i + 1];
            string expected = expectedAckFields[i];

            if (!string.Equals(actual, expected, StringComparison.OrdinalIgnoreCase))
            {
                return false;
            }
        }

        return true;
    }

    private sealed class PendingRequest
    {
        public PendingRequest(
            Func<ParsedProtocolFrame, bool> responseMatcher,
            TaskCompletionSource<ParsedProtocolFrame> taskCompletionSource)
        {
            ResponseMatcher = responseMatcher;
            TaskCompletionSource = taskCompletionSource;
        }

        public Func<ParsedProtocolFrame, bool> ResponseMatcher { get; }

        public TaskCompletionSource<ParsedProtocolFrame> TaskCompletionSource { get; }
    }
    public Task<ParsedProtocolFrame> GetSelfTestAsync(
        CancellationToken cancellationToken = default)
    {
        return SendRequestAsync(
            ProtocolCommandBuilder.Get("SELFTEST"),
            frame => frame.Kind == ProtocolMessageKind.SelfTest,
            TimeSpan.FromSeconds(2),
            cancellationToken);
    }
}