namespace MultiSensorUpper.Models;

public sealed class AlarmDefinition
{
    public int Bit { get; init; }

    public int MaskValue { get; init; }

    public required string Code { get; init; }

    public required string Description { get; init; }
}

public static class AlarmCatalog
{
    public static IReadOnlyList<AlarmDefinition> Definitions { get; } =
    [
        new AlarmDefinition
        {
            Bit = 0,
            MaskValue = 1,
            Code = "TEMP_HIGH",
            Description = "温度超过阈值"
        },
        new AlarmDefinition
        {
            Bit = 1,
            MaskValue = 2,
            Code = "TILT_HIGH",
            Description = "倾角超过阈值"
        },
        new AlarmDefinition
        {
            Bit = 2,
            MaskValue = 4,
            Code = "VIB_HIGH",
            Description = "振动超过阈值"
        },
        new AlarmDefinition
        {
            Bit = 3,
            MaskValue = 8,
            Code = "DS18B20_ERROR",
            Description = "温度传感器异常"
        },
        new AlarmDefinition
        {
            Bit = 4,
            MaskValue = 16,
            Code = "MPU6050_ERROR",
            Description = "MPU6050 姿态传感器异常"
        },
        new AlarmDefinition
        {
            Bit = 5,
            MaskValue = 32,
            Code = "ADC_ERROR",
            Description = "ADC 采样异常"
        },
        new AlarmDefinition
        {
            Bit = 6,
            MaskValue = 64,
            Code = "COMM_TIMEOUT",
            Description = "通信超时"
        },
        new AlarmDefinition
        {
            Bit = 7,
            MaskValue = 128,
            Code = "LOCAL_ALARM",
            Description = "本地报警触发"
        }
    ];

    public static IReadOnlyList<AlarmDisplayItem> BuildActiveItems(int alarmMask)
    {
        return Definitions
            .Where(x => (alarmMask & x.MaskValue) != 0)
            .Select(x => new AlarmDisplayItem
            {
                Bit = x.Bit,
                MaskValue = x.MaskValue,
                Code = x.Code,
                Description = x.Description,
                IsActive = true,
                UpdatedAt = DateTime.Now
            })
            .ToList();
    }

    public static string GetAlarmText(int alarmMask)
    {
        IReadOnlyList<AlarmDisplayItem> items = BuildActiveItems(alarmMask);

        if (items.Count == 0)
        {
            return "无报警";
        }

        return string.Join("、", items.Select(x => x.Code));
    }
}