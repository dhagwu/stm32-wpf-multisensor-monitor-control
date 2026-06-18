using MultiSensorUpper.Models;

namespace MultiSensorUpper.Services;

public sealed class SerialLogService : ISerialLogService
{
    private readonly List<SerialLogEntry> _entries = [];
    private readonly object _lock = new();

    public event EventHandler<SerialLogEntry>? LogAdded;

    public IReadOnlyList<SerialLogEntry> Snapshot()
    {
        lock (_lock)
        {
            return _entries.ToList();
        }
    }

    public void Add(SerialLogDirection direction, string text)
    {
        SerialLogEntry entry = new()
        {
            Direction = direction,
            Text = text
        };

        lock (_lock)
        {
            _entries.Add(entry);

            if (_entries.Count > 1000)
            {
                _entries.RemoveAt(0);
            }
        }

        LogAdded?.Invoke(this, entry);
    }

    public void Clear()
    {
        lock (_lock)
        {
            _entries.Clear();
        }
    }
}