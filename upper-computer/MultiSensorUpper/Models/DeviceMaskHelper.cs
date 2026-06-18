namespace MultiSensorUpper.Models;

public static class DeviceMaskHelper
{
    public static string GetModeText(int mode)
    {
        return mode switch
        {
            0 => "MONITOR",
            1 => "MANUAL",
            2 => "CALIBRATION",
            3 => "SELF_TEST",
            _ => $"UNKNOWN({mode})"
        };
    }

    public static IReadOnlyList<string> GetSensorStatusItems(int mask)
    {
        List<string> items = [];

        if ((mask & 1) != 0)
        {
            items.Add("ADC 正常");
        }

        if ((mask & 2) != 0)
        {
            items.Add("DS18B20 正常");
        }

        if ((mask & 4) != 0)
        {
            items.Add("MPU6050 正常");
        }

        if ((mask & 8) != 0)
        {
            items.Add("KEY 正常");
        }

        if ((mask & 16) != 0)
        {
            items.Add("UART 正常");
        }

        return items;
    }

    public static IReadOnlyList<string> GetAlarmItems(int mask)
    {
        List<string> items = [];

        if ((mask & 1) != 0)
        {
            items.Add("TEMP_HIGH");
        }

        if ((mask & 2) != 0)
        {
            items.Add("TILT_HIGH");
        }

        if ((mask & 4) != 0)
        {
            items.Add("VIB_HIGH");
        }

        if ((mask & 8) != 0)
        {
            items.Add("DS18B20_ERROR");
        }

        if ((mask & 16) != 0)
        {
            items.Add("MPU6050_ERROR");
        }

        if ((mask & 32) != 0)
        {
            items.Add("ADC_ERROR");
        }

        if ((mask & 64) != 0)
        {
            items.Add("COMM_TIMEOUT");
        }

        if ((mask & 128) != 0)
        {
            items.Add("LOCAL_ALARM");
        }

        return items;
    }
}