using MultiSensorUpper.Models;

namespace MultiSensorUpper.Protocol;

public sealed class ProtocolParser
{
    public ParsedProtocolFrame Parse(ProtocolFrame frame)
    {
        string[] fields = frame.Payload
            .Split(',', StringSplitOptions.None)
            .Select(x => x.Trim())
            .ToArray();

        if (fields.Length == 0 || string.IsNullOrWhiteSpace(fields[0]))
        {
            return BuildUnknown(frame, fields, "空协议帧");
        }

        string name = fields[0].ToUpperInvariant();

        try
        {
            return name switch
            {
                "ACK" => ParseAck(frame, fields),
                "ERR" => ParseError(frame, fields),
                "INFO" => ParseInfo(frame, fields),
                "STATUS" => ParseStatus(frame, fields),
                "CONFIG" => ParseConfig(frame, fields),
                "STATS" => ParseStats(frame, fields),
                "SELFTEST" => ParseSelfTest(frame, fields),
                "TEL" => ParseTelemetry(frame, fields),
                "EVT" => ParseEvent(frame, fields),
                _ => BuildUnknown(frame, fields, $"未知帧类型：{name}")
            };
        }
        catch (Exception ex)
        {
            return BuildUnknown(frame, fields, $"解析失败：{ex.Message}");
        }
    }

    private static ParsedProtocolFrame ParseAck(ProtocolFrame frame, string[] fields)
    {
        EnsureFieldCount(fields, 2, "ACK");

        return new ParsedProtocolFrame
        {
            Frame = frame,
            Kind = ProtocolMessageKind.Ack,
            Name = "ACK",
            Fields = fields,
            Data = fields.Skip(1).ToArray(),
            DisplayText = frame.RawText
        };
    }

    private static ParsedProtocolFrame ParseError(ProtocolFrame frame, string[] fields)
    {
        EnsureFieldCount(fields, 3, "ERR");

        ProtocolError error = new()
        {
            Code = ToInt(fields, 1),
            Text = fields[2]
        };

        return new ParsedProtocolFrame
        {
            Frame = frame,
            Kind = ProtocolMessageKind.Error,
            Name = "ERR",
            Fields = fields,
            Data = error,
            DisplayText = $"ERR {error.Code} {error.Text}：{error.Description}"
        };
    }

    private static ParsedProtocolFrame ParseInfo(ProtocolFrame frame, string[] fields)
    {
        EnsureFieldCount(fields, 10, "INFO");

        DeviceInfo info = new()
        {
            DeviceId = fields[1],
            DeviceName = fields[2],
            ProtocolMajor = ToInt(fields, 3),
            ProtocolMinor = ToInt(fields, 4),
            FirmwareMajor = ToInt(fields, 5),
            FirmwareMinor = ToInt(fields, 6),
            FirmwarePatch = ToInt(fields, 7),
            HardwareMajor = ToInt(fields, 8),
            HardwareMinor = ToInt(fields, 9)
        };

        return new ParsedProtocolFrame
        {
            Frame = frame,
            Kind = ProtocolMessageKind.Info,
            Name = "INFO",
            Fields = fields,
            Data = info,
            DisplayText = $"{info.DeviceName} FW {info.FirmwareVersion}"
        };
    }

    private static ParsedProtocolFrame ParseStatus(ProtocolFrame frame, string[] fields)
    {
        EnsureFieldCount(fields, 4, "STATUS");

        DeviceStatus status = new()
        {
            Mode = ToInt(fields, 1),
            SensorStatusMask = ToInt(fields, 2),
            AlarmMask = ToInt(fields, 3)
        };

        return new ParsedProtocolFrame
        {
            Frame = frame,
            Kind = ProtocolMessageKind.Status,
            Name = "STATUS",
            Fields = fields,
            Data = status,
            DisplayText = $"模式={status.ModeText}, 传感器={status.SensorStatusMask}, 报警={status.AlarmMask}"
        };
    }

    private static ParsedProtocolFrame ParseConfig(ProtocolFrame frame, string[] fields)
    {
        EnsureFieldCount(fields, 12, "CONFIG");

        DeviceConfig config = new()
        {
            TelemetryPeriodMs = ToInt(fields, 1),
            KeyScanPeriodMs = ToInt(fields, 2),
            KeyDebounceCount = ToInt(fields, 3),
            KeyLongPressMs = ToInt(fields, 4),
            TempHighX100 = ToInt(fields, 5),
            TiltHighX100 = ToInt(fields, 6),
            VibrationHighMg = ToInt(fields, 7),
            CommTimeoutMs = ToInt(fields, 8),
            AutoUploadEnabled = ToBool(fields, 9),
            BuzzerEnabled = ToBool(fields, 10),
            AlarmLatchEnabled = ToBool(fields, 11)
        };

        return new ParsedProtocolFrame
        {
            Frame = frame,
            Kind = ProtocolMessageKind.Config,
            Name = "CONFIG",
            Fields = fields,
            Data = config,
            DisplayText = $"TEL周期={config.TelemetryPeriodMs}ms, 蜂鸣器={config.BuzzerEnabled}"
        };
    }

    private static ParsedProtocolFrame ParseStats(ProtocolFrame frame, string[] fields)
    {
        EnsureFieldCount(fields, 10, "STATS");

        CommStats stats = new()
        {
            RxBytes = ToInt(fields, 1),
            TxBytes = ToInt(fields, 2),
            RxFrames = ToInt(fields, 3),
            TxFrames = ToInt(fields, 4),
            ParsedFrames = ToInt(fields, 5),
            DroppedFrames = ToInt(fields, 6),
            FormatErrors = ToInt(fields, 7),
            UnknownCommands = ToInt(fields, 8),
            LastRxTimeMs = ToInt(fields, 9)
        };

        return new ParsedProtocolFrame
        {
            Frame = frame,
            Kind = ProtocolMessageKind.Stats,
            Name = "STATS",
            Fields = fields,
            Data = stats,
            DisplayText = $"RX帧={stats.RxFrames}, TX帧={stats.TxFrames}, 错误={stats.FormatErrors}"
        };
    }

    private static ParsedProtocolFrame ParseSelfTest(ProtocolFrame frame, string[] fields)
    {
        EnsureFieldCount(fields, 8, "SELFTEST");

        SelfTestResult result = new()
        {
            LedOk = ToBool(fields, 1),
            BuzzerOk = ToBool(fields, 2),
            AdcOk = ToBool(fields, 3),
            Ds18b20Ok = ToBool(fields, 4),
            Mpu6050Ok = ToBool(fields, 5),
            UartOk = ToBool(fields, 6),
            ResultMask = ToInt(fields, 7)
        };

        return new ParsedProtocolFrame
        {
            Frame = frame,
            Kind = ProtocolMessageKind.SelfTest,
            Name = "SELFTEST",
            Fields = fields,
            Data = result,
            DisplayText = result.IsPassed ? "自检通过" : $"自检失败，mask={result.ResultMask}"
        };
    }

    private static ParsedProtocolFrame ParseTelemetry(ProtocolFrame frame, string[] fields)
    {
        EnsureFieldCount(fields, 21, "TEL");

        TelemetryData data = new()
        {
            Sequence = ToInt(fields, 1),
            UptimeMs = ToInt(fields, 2),
            Mode = ToInt(fields, 3),
            SensorStatusMask = ToInt(fields, 4),
            AlarmMask = ToInt(fields, 5),
            TemperatureX100 = ToInt(fields, 6),
            PotRaw = ToInt(fields, 7),
            PotPermille = ToInt(fields, 8),
            AccXMg = ToInt(fields, 9),
            AccYMg = ToInt(fields, 10),
            AccZMg = ToInt(fields, 11),
            GyroXDpsX100 = ToInt(fields, 12),
            GyroYDpsX100 = ToInt(fields, 13),
            GyroZDpsX100 = ToInt(fields, 14),
            RollX100 = ToInt(fields, 15),
            PitchX100 = ToInt(fields, 16),
            VibrationMg = ToInt(fields, 17),
            KeyMask = ToInt(fields, 18),
            LedMask = ToInt(fields, 19),
            BuzzerState = ToInt(fields, 20)
        };

        return new ParsedProtocolFrame
        {
            Frame = frame,
            Kind = ProtocolMessageKind.Telemetry,
            Name = "TEL",
            Fields = fields,
            Data = data,
            DisplayText = $"TEL#{data.Sequence}, T={data.TemperatureC:F2}℃, Vib={data.VibrationMg}mg, Alarm={data.AlarmMask}"
        };
    }

    private static ParsedProtocolFrame ParseEvent(ProtocolFrame frame, string[] fields)
    {
        EnsureFieldCount(fields, 5, "EVT");

        DeviceEvent deviceEvent = new()
        {
            TimestampMs = ToInt(fields, 1),
            EventType = fields[2],
            EventCode = fields[3],
            Value = fields[4]
        };

        return new ParsedProtocolFrame
        {
            Frame = frame,
            Kind = ProtocolMessageKind.Event,
            Name = "EVT",
            Fields = fields,
            Data = deviceEvent,
            DisplayText = $"{deviceEvent.EventType}/{deviceEvent.EventCode}={deviceEvent.Value}"
        };
    }

    private static ParsedProtocolFrame BuildUnknown(
        ProtocolFrame frame,
        IReadOnlyList<string> fields,
        string reason)
    {
        return new ParsedProtocolFrame
        {
            Frame = frame,
            Kind = ProtocolMessageKind.Unknown,
            Name = "UNKNOWN",
            Fields = fields,
            Data = reason,
            DisplayText = reason
        };
    }

    private static void EnsureFieldCount(string[] fields, int minCount, string frameName)
    {
        if (fields.Length < minCount)
        {
            throw new FormatException(
                $"{frameName} 字段数量不足，期望至少 {minCount} 个，实际 {fields.Length} 个。");
        }
    }

    private static int ToInt(string[] fields, int index)
    {
        if (!int.TryParse(fields[index], out int value))
        {
            throw new FormatException($"字段 {index} 不是合法整数：{fields[index]}");
        }

        return value;
    }

    private static bool ToBool(string[] fields, int index)
    {
        return ToInt(fields, index) != 0;
    }
}