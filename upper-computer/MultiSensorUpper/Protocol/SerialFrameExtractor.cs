using System.Text;

namespace MultiSensorUpper.Protocol;

public sealed class SerialFrameExtractor
{
    private const int MaxBufferChars = 8192;

    private readonly StringBuilder _buffer = new();
    private readonly object _lock = new();

    public IReadOnlyList<ProtocolFrame> Append(string incomingText)
    {
        List<ProtocolFrame> frames = [];

        if (string.IsNullOrEmpty(incomingText))
        {
            return frames;
        }

        lock (_lock)
        {
            string cleanedText = incomingText
                .Replace("\r", string.Empty)
                .Replace("\n", string.Empty);

            _buffer.Append(cleanedText);

            while (true)
            {
                string current = _buffer.ToString();

                int start = current.IndexOf('$');

                if (start < 0)
                {
                    _buffer.Clear();
                    break;
                }

                if (start > 0)
                {
                    _buffer.Remove(0, start);
                    current = _buffer.ToString();
                }

                int end = current.IndexOf('$', 1);

                if (end < 0)
                {
                    if (_buffer.Length > MaxBufferChars)
                    {
                        _buffer.Clear();
                    }

                    break;
                }

                string rawText = current[..(end + 1)];
                string payload = current.Substring(1, end - 1).Trim();

                _buffer.Remove(0, end + 1);

                frames.Add(new ProtocolFrame
                {
                    RawText = rawText,
                    Payload = payload,
                    ReceivedAt = DateTime.Now
                });
            }
        }

        return frames;
    }

    public void Reset()
    {
        lock (_lock)
        {
            _buffer.Clear();
        }
    }
}