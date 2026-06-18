using MultiSensorUpper.Models;

namespace MultiSensorUpper.Services;

public interface ISerialLogService
{
    event EventHandler<SerialLogEntry>? LogAdded;

    IReadOnlyList<SerialLogEntry> Snapshot();

    void Add(SerialLogDirection direction, string text);

    void Clear();
}