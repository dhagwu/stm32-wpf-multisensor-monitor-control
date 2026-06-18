namespace MultiSensorUpper.Models;

public sealed class AlarmDisplayItem
{
    public int Bit { get; init; }

    public int MaskValue { get; init; }

    public required string Code { get; init; }

    public required string Description { get; init; }

    public bool IsActive { get; init; }

    public DateTime UpdatedAt { get; init; } = DateTime.Now;

    public string ActiveText => IsActive ? "触发" : "正常";

    public string TimeText => UpdatedAt.ToString("HH:mm:ss.fff");
}