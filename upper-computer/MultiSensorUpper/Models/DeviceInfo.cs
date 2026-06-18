namespace MultiSensorUpper.Models;

public sealed class DeviceInfo
{
    public required string DeviceId { get; init; }

    public required string DeviceName { get; init; }

    public int ProtocolMajor { get; init; }

    public int ProtocolMinor { get; init; }

    public int FirmwareMajor { get; init; }

    public int FirmwareMinor { get; init; }

    public int FirmwarePatch { get; init; }

    public int HardwareMajor { get; init; }

    public int HardwareMinor { get; init; }

    public string ProtocolVersion => $"{ProtocolMajor}.{ProtocolMinor}";

    public string FirmwareVersion => $"{FirmwareMajor}.{FirmwareMinor}.{FirmwarePatch}";

    public string HardwareVersion => $"{HardwareMajor}.{HardwareMinor}";
}